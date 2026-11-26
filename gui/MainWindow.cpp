#include "MainWindow.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QActionGroup>
#include <QFrame>
#include <QMimeData>
#include <QProgressDialog>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QUrl>
#include <QTabWidget>
#include <QTextStream>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <cmath>

#include "HistogramWidget.h"
#include "ImageViewer.h"
#include "TaskAPanel.h"
#include "TaskBPanel.h"
#include "Theme.h"
#include "common/Histogram.h"
#include "common/ImageUtils.h"
#include "task_a/TaskAController.h"
#include "task_b/TaskBController.h"

using ResultList = std::vector<seg::NamedResult>;

MainWindow::MainWindow() {
    setWindowTitle("Image Segmentation - Project 4");
    resize(1280, 800);

    setAcceptDrops(true);

    // ---- left column: title, open button, task tabs ----
    panelA_ = new TaskAPanel;
    panelB_ = new TaskBPanel;
    tabs_ = new QTabWidget;
    tabs_->addTab(panelA_, "A  Thresholding");
    tabs_->addTab(panelB_, "B  Segmentation");

    colourLabels_ = new QCheckBox("Colour-code the regions");
    colourLabels_->setToolTip("Show every result as a map where each region gets its own colour.");

    auto* title = new QLabel("Segmentation Studio");
    title->setObjectName("title");
    auto* subtitle = new QLabel("Open an image, pick a method, press Run.");
    subtitle->setObjectName("subtitle");
    subtitle->setWordWrap(true);
    auto* openBtn = new QPushButton("Open an image...");

    auto* left = new QWidget;
    auto* leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(8);
    leftLayout->addWidget(title);
    leftLayout->addWidget(subtitle);
    leftLayout->addWidget(openBtn);
    leftLayout->addWidget(tabs_, 1);
    leftLayout->addWidget(colourLabels_);
    left->setFixedWidth(360);

    // ---- right column: image grid + histogram ----
    viewArea_ = new QWidget;
    grid_ = new QGridLayout(viewArea_);
    grid_->setContentsMargins(0, 0, 0, 0);
    grid_->setSpacing(6);

    histogram_ = new HistogramWidget;

    auto* right = new QWidget;
    auto* rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->addWidget(viewArea_, 1);
    rightLayout->addWidget(histogram_);

    auto* central = new QWidget;
    central->setObjectName("central");
    auto* centralLayout = new QHBoxLayout(central);
    centralLayout->setContentsMargins(14, 8, 14, 10);
    centralLayout->setSpacing(14);
    centralLayout->addWidget(left);
    centralLayout->addWidget(right, 1);
    setCentralWidget(central);

    // ---- menus ----
    openAct_ = new QAction("&Open image...", this);
    openAct_->setShortcut(QKeySequence::Open);
    saveAct_ = new QAction("&Save all shown results...", this);
    saveAct_->setShortcut(QKeySequence::Save);
    batchAct_ = new QAction("&Batch export (all methods, many images)...", this);
    auto* quitAct = new QAction("&Quit", this);
    quitAct->setShortcut(QKeySequence::Quit);
    QMenu* file = menuBar()->addMenu("&File");
    file->addAction(openAct_);
    file->addAction(saveAct_);
    file->addSeparator();
    file->addAction(batchAct_);
    file->addSeparator();
    file->addAction(quitAct);

    runAct_ = new QAction("&Run selected method", this);
    runAct_->setShortcut(Qt::Key_F5);
    runAllAct_ = new QAction("Run &all methods and compare", this);
    runAllAct_->setShortcut(Qt::Key_F6);
    QMenu* run = menuBar()->addMenu("&Run");
    run->addAction(runAct_);
    run->addAction(runAllAct_);

    QMenu* view = menuBar()->addMenu("&Theme");
    auto* themeGroup = new QActionGroup(this);
    for (const QString& n : theme::names()) {
        QAction* a = view->addAction(n);
        a->setCheckable(true);
        a->setChecked(n == theme::current().name);
        themeGroup->addAction(a);
        connect(a, &QAction::triggered, this, [this, n]() { setThemeByName(n); });
    }
    connect(openBtn, &QPushButton::clicked, this, &MainWindow::openImage);

    connect(openAct_, &QAction::triggered, this, &MainWindow::openImage);
    connect(saveAct_, &QAction::triggered, this, &MainWindow::saveAllResults);
    connect(batchAct_, &QAction::triggered, this, &MainWindow::batchExport);
    connect(quitAct, &QAction::triggered, this, &QWidget::close);
    connect(runAct_, &QAction::triggered, this, &MainWindow::runSelected);
    connect(runAllAct_, &QAction::triggered, this, &MainWindow::runAll);
    connect(panelA_, &TaskAPanel::runRequested, this, &MainWindow::runSelected);
    connect(panelA_, &TaskAPanel::runAllRequested, this, &MainWindow::runAll);
    connect(panelB_, &TaskBPanel::runRequested, this, &MainWindow::runSelected);
    connect(panelB_, &TaskBPanel::runAllRequested, this, &MainWindow::runAll);
    connect(tabs_, &QTabWidget::currentChanged, this, [this]() { updateHistogram(); });
    connect(colourLabels_, &QCheckBox::toggled, this, [this]() { rebuildViews(); });

    statusBar()->showMessage("Welcome! Open an image to start (Ctrl+O) or drag one into the window.");
    rebuildViews();
}

void MainWindow::setThemeByName(const QString& name) {
    theme::apply(name);
    QSettings().setValue("theme", name);
    rebuildViews();
    update();
}

void MainWindow::dragEnterEvent(QDragEnterEvent* e) {
    if (e->mimeData()->hasUrls()) e->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* e) {
    for (const QUrl& u : e->mimeData()->urls()) {
        if (u.isLocalFile() && !busy_) {
            loadImageFile(u.toLocalFile());
            break;
        }
    }
}

bool MainWindow::loadImageFile(const QString& path) {
    QImage img(path);
    if (img.isNull()) {
        QMessageBox::warning(this, "Open failed", "Could not read the image:\n" + path);
        return false;
    }
    imagePath_ = path;
    originalQ_ = img;
    original_ = gui::fromQImage(img);
    results_.clear();
    setWindowTitle("Image Segmentation - " + QFileInfo(path).fileName());
    statusBar()->showMessage(QString("%1: %2 x %3, %4").arg(QFileInfo(path).fileName()).arg(original_.width)
                                 .arg(original_.height).arg(original_.channels == 1 ? "gray" : "colour"));
    rebuildViews();
    return true;
}

void MainWindow::openImage() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Open image", QString(), "Images (*.png *.jpg *.jpeg *.bmp *.tif *.tiff *.pgm *.ppm *.gif);;All files (*)");
    if (!path.isEmpty()) loadImageFile(path);
}

QImage MainWindow::displayImage(const seg::NamedResult& r) const {
    if (colourLabels_->isChecked() && r.result.labels.numLabels > 0)
        return gui::toQImage(seg::labelsToPalette(r.result.labels));
    return gui::toQImage(r.result.visual);
}

void MainWindow::rebuildViews() {
    while (QLayoutItem* item = grid_->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    for (int i = 0; i < 6; ++i) {
        grid_->setColumnStretch(i, 0);
        grid_->setRowStretch(i, 0);
    }

    if (original_.empty()) {  // friendly empty state
        auto* card = new QFrame;
        card->setObjectName("welcome");
        auto* v = new QVBoxLayout(card);
        v->setAlignment(Qt::AlignCenter);
        auto* t = new QLabel("Welcome!");
        t->setObjectName("welcomeTitle");
        t->setAlignment(Qt::AlignCenter);
        auto* s = new QLabel("Drag an image here, or press the button.\nTry the brain MRI, the chest CT, or a colour photo.");
        s->setObjectName("welcomeText");
        s->setAlignment(Qt::AlignCenter);
        auto* b = new QPushButton("Open an image...");
        b->setFixedWidth(220);
        connect(b, &QPushButton::clicked, this, &MainWindow::openImage);
        v->addStretch(1);
        v->addWidget(t);
        v->addWidget(s);
        v->addSpacing(10);
        v->addWidget(b, 0, Qt::AlignCenter);
        v->addStretch(1);
        grid_->addWidget(card, 0, 0);
        grid_->setColumnStretch(0, 1);
        grid_->setRowStretch(0, 1);
        updateHistogram();
        return;
    }

    struct Item { QString title; QImage image; QString caption; };
    std::vector<Item> items;
    items.push_back({"Original", originalQ_, QString()});
    for (const auto& r : results_) {
        QString cap = r.result.info.empty() ? QString() : QString::fromStdString(r.result.info);
        cap += QString("  (%1 ms)").arg(r.result.elapsedMs, 0, 'f', 0);
        items.push_back({QString::fromStdString(r.title), displayImage(r), cap});
    }

    const int cols = items.size() <= 2 ? 2 : 3;
    const int rows = (int(items.size()) + cols - 1) / cols;
    for (int i = 0; i < int(items.size()); ++i) {
        auto* v = new ImageViewer;
        v->setContent(items[size_t(i)].title, items[size_t(i)].image, items[size_t(i)].caption);
        grid_->addWidget(v, i / cols, i % cols);
    }
    for (int c = 0; c < cols; ++c) grid_->setColumnStretch(c, 1);
    for (int r = 0; r < rows; ++r) grid_->setRowStretch(r, 1);

    updateHistogram();
}

void MainWindow::updateHistogram() {
    const bool show = tabs_->currentIndex() == 0 && !original_.empty();
    histogram_->setVisible(show);
    if (!show) return;

    histogram_->setHistogram(seg::computeHistogram(original_));
    static const QColor colours[] = {QColor(255, 99, 71), QColor(80, 200, 120), QColor(80, 160, 255),
                                     QColor(255, 200, 60), QColor(200, 120, 255), QColor(0, 210, 210)};
    QVector<ThresholdMarker> markers;
    if (resultsAreTaskA_) {
        int i = 0;
        for (const auto& r : results_) {
            if (r.result.thresholds.empty()) continue;  // local methods have no single threshold
            markers.push_back({QString::fromStdString(r.title), colours[i++ % 6], r.result.thresholds});
        }
    }
    histogram_->setMarkers(markers);
}

void MainWindow::setBusy(bool busy) {
    busy_ = busy;
    tabs_->setEnabled(!busy);
    for (QAction* a : {openAct_, saveAct_, batchAct_, runAct_, runAllAct_}) a->setEnabled(!busy);
    if (busy) QApplication::setOverrideCursor(Qt::BusyCursor);
    else QApplication::restoreOverrideCursor();
}

void MainWindow::runSelected() {
    if (tabs_->currentIndex() == 0) startJob(panelA_->selectedJob(), true);
    else startJob(panelB_->selectedJob(), false);
}

void MainWindow::runAll() {
    if (tabs_->currentIndex() == 0) startJob(panelA_->allJob(), true);
    else startJob(panelB_->allJob(), false);
}

void MainWindow::startJob(const gui::Job& job, bool taskA) {
    if (busy_) return;
    if (original_.empty()) {
        statusBar()->showMessage("Open an image first (Ctrl+O).", 5000);
        return;
    }
    setBusy(true);
    statusBar()->showMessage("Running...");

    auto* watcher = new QFutureWatcher<ResultList>(this);
    connect(watcher, &QFutureWatcher<ResultList>::finished, this, [this, watcher, taskA]() {
        results_ = watcher->result();
        resultsAreTaskA_ = taskA;
        watcher->deleteLater();
        setBusy(false);
        rebuildViews();
        if (results_.empty()) {
            statusBar()->showMessage("The method failed (not enough memory?). Try a smaller image or other settings.");
            return;
        }
        double total = 0.0;
        for (const auto& r : results_) total += r.result.elapsedMs;
        statusBar()->showMessage(QString("Done: %1 result(s), %2 ms").arg(results_.size()).arg(total, 0, 'f', 0));
    });

    const seg::Image img = original_;
    watcher->setFuture(QtConcurrent::run([job, img]() -> ResultList {
        try {
            return job(img);
        } catch (...) {
            return ResultList();
        }
    }));
}

void MainWindow::saveAllResults() {
    if (results_.empty()) {
        statusBar()->showMessage("Nothing to save yet - run a method first.", 5000);
        return;
    }
    const QString dir = QFileDialog::getExistingDirectory(this, "Save results to folder");
    if (dir.isEmpty()) return;
    const QString base = imagePath_.isEmpty() ? "image" : QFileInfo(imagePath_).completeBaseName();
    const QString task = resultsAreTaskA_ ? "a" : "b";
    int saved = 0;
    for (const auto& r : results_) {
        const QString path = QDir(dir).filePath(QString("%1_%2_%3.png").arg(base, task, QString::fromStdString(r.tag)));
        if (displayImage(r).save(path)) ++saved;
    }
    statusBar()->showMessage(QString("Saved %1 image(s) to %2").arg(saved).arg(dir), 8000);
}

void MainWindow::batchExport() {
    if (busy_) return;
    const QStringList files = QFileDialog::getOpenFileNames(
        this, "Choose the images to process", QString(), "Images (*.png *.jpg *.jpeg *.bmp *.tif *.tiff *.pgm *.ppm *.gif)");
    if (files.isEmpty()) return;
    const QString outDir = QFileDialog::getExistingDirectory(this, "Choose the output folder");
    if (outDir.isEmpty()) return;

    const seg::TaskAParams pa = panelA_->params();
    const seg::TaskBParams pb = panelB_->params();
    setBusy(true);
    statusBar()->showMessage("Batch export running...");

    auto* progress = new QProgressDialog("Running every method on " + QString::number(files.size()) +
                                             " image(s)...", QString(), 0, 0, this);
    progress->setWindowModality(Qt::WindowModal);
    progress->setMinimumDuration(0);
    progress->setCancelButton(nullptr);
    progress->show();

    auto* watcher = new QFutureWatcher<int>(this);
    connect(watcher, &QFutureWatcher<int>::finished, this, [this, watcher, progress, outDir]() {
        const int n = watcher->result();
        watcher->deleteLater();
        progress->close();
        progress->deleteLater();
        setBusy(false);
        statusBar()->showMessage(QString("Batch export finished: %1 file(s) written to %2").arg(n).arg(outDir), 10000);
        QMessageBox::information(this, "Batch export", QString("Wrote %1 file(s) to\n%2\n(summary.csv lists thresholds and timings)")
                                                           .arg(n).arg(outDir));
    });

    watcher->setFuture(QtConcurrent::run([files, outDir, pa, pb]() -> int {
        int written = 0;
        QFile csv(QDir(outDir).filePath("summary.csv"));
        QTextStream out;
        const bool csvOk = csv.open(QIODevice::WriteOnly | QIODevice::Text);
        if (csvOk) {
            out.setDevice(&csv);
            out << "image,task,method,thresholds,regions,time_ms,info\n";
        }
        for (const QString& file : files) {
            const QImage q(file);
            if (q.isNull()) continue;
            const seg::Image img = gui::fromQImage(q);
            const QString base = QFileInfo(file).completeBaseName();
            try {
                for (int task = 0; task < 2; ++task) {
                    const ResultList rs = task == 0 ? seg::TaskAController::runAll(img, pa)
                                                    : seg::TaskBController::runAll(img, pb);
                    for (const auto& r : rs) {
                        const QString stem = QString("%1_%2_%3").arg(base, task == 0 ? "a" : "b", QString::fromStdString(r.tag));
                        if (gui::toQImage(r.result.visual).save(QDir(outDir).filePath(stem + ".png"))) ++written;
                        if (task == 1 && gui::toQImage(seg::labelsToPalette(r.result.labels))
                                             .save(QDir(outDir).filePath(stem + "_labels.png")))
                            ++written;
                        if (csvOk) {
                            QString th;
                            for (size_t i = 0; i < r.result.thresholds.size(); ++i)
                                th += (i ? " " : "") + QString::number(r.result.thresholds[i]);
                            out << base << ',' << (task == 0 ? 'A' : 'B') << ",\"" << QString::fromStdString(r.title) << "\",\""
                                << th << "\"," << r.result.labels.numLabels << ','
                                << QString::number(r.result.elapsedMs, 'f', 1) << ",\""
                                << QString::fromStdString(r.result.info) << "\"\n";
                        }
                    }
                }
            } catch (...) {
                // skip this image, continue with the next one
            }
        }
        return written;
    }));
}
