#include "TaskAPanel.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "task_a/LocalThreshold.h"
#include "task_a/OptimalThreshold.h"
#include "task_a/OtsuThreshold.h"
#include "task_a/SpectralThreshold.h"

namespace {
enum Method { OptimalGmm, OptimalIter, Otsu, Spectral, LocalMean, LocalNiblack, LocalSauvola };

const char* kDescriptions[] = {
    "Fits two bell curves to the histogram and cuts where they cross. Good when the picture has a dark group and a bright group.",
    "Repeats \"halfway between the two group averages\" until it settles. Simple and very stable.",
    "Picks the gray level that separates dark and bright pixels as cleanly as possible.",
    "Like Otsu, but splits the image into more than two groups (for example background / soft tissue / bone).",
    "Decides pixel by pixel using the average of the neighbourhood. Great when the lighting is uneven.",
    "A local method that also looks at how much the neighbourhood varies.",
    "Niblack's more careful cousin. Handles noisy or flat areas better.",
};
}  // namespace

TaskAPanel::TaskAPanel(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(10);

    method_ = new QComboBox;
    method_->addItems({"Optimal (Gaussian mixture)", "Optimal (iterative mean)", "Otsu", "Spectral (multi-level)",
                       "Local - mean", "Local - Niblack", "Local - Sauvola"});

    desc_ = new QLabel;
    desc_->setObjectName("desc");
    desc_->setWordWrap(true);

    classes_ = new QSpinBox;
    classes_->setRange(2, 8);
    classes_->setValue(3);
    classes_->setToolTip("How many gray-level groups to find. Cuts = groups - 1.");

    window_ = new QSpinBox;
    window_->setRange(3, 301);
    window_->setSingleStep(2);
    window_->setValue(31);
    window_->setToolTip("Size of the square neighbourhood in pixels (always made odd).");

    k_ = new QDoubleSpinBox;
    k_->setRange(-1.0, 1.0);
    k_->setSingleStep(0.05);
    k_->setDecimals(2);
    k_->setValue(0.2);
    k_->setToolTip("Niblack: usually about -0.2.  Sauvola: usually 0.2 - 0.5.");

    c_ = new QDoubleSpinBox;
    c_->setRange(-50.0, 50.0);
    c_->setValue(5.0);
    c_->setToolTip("Local mean: the cut is the neighbourhood average minus this value.");

    auto* methodBox = new QGroupBox("1. Choose a method");
    auto* methodLayout = new QVBoxLayout(methodBox);
    methodLayout->addWidget(method_);
    methodLayout->addWidget(desc_);

    auto* settingsBox = new QGroupBox("2. Adjust the settings");
    auto* form = new QFormLayout(settingsBox);
    form->addRow("Number of classes", classes_);
    form->addRow("Window size", window_);
    form->addRow("Sensitivity (k)", k_);
    form->addRow("Offset (C)", c_);

    auto* run = new QPushButton("Run this method");
    auto* runAll = new QPushButton("Compare all methods");
    runAll->setObjectName("secondary");
    runAll->setToolTip("Runs every thresholding method and shows them side by side");

    layout->addWidget(methodBox);
    layout->addWidget(settingsBox);
    layout->addWidget(run);
    layout->addWidget(runAll);
    layout->addStretch(1);

    connect(run, &QPushButton::clicked, this, &TaskAPanel::runRequested);
    connect(runAll, &QPushButton::clicked, this, &TaskAPanel::runAllRequested);
    connect(method_, &QComboBox::currentIndexChanged, this, [this]() { updateEnabled(); });
    updateEnabled();
}

void TaskAPanel::updateEnabled() {
    const int m = method_->currentIndex();
    desc_->setText(kDescriptions[m]);
    classes_->setEnabled(m == Spectral);
    window_->setEnabled(m >= LocalMean);
    k_->setEnabled(m == LocalNiblack || m == LocalSauvola);
    c_->setEnabled(m == LocalMean);
    if (m == LocalNiblack && k_->value() > 0) k_->setValue(-0.2);
    if (m == LocalSauvola && k_->value() < 0) k_->setValue(0.2);
}

seg::TaskAParams TaskAPanel::params() const {
    seg::TaskAParams p;
    p.spectralClasses = classes_->value();
    p.localWindow = window_->value() | 1;  // odd
    p.localK = k_->value();
    return p;
}

gui::Job TaskAPanel::allJob() const {
    const seg::TaskAParams p = params();
    return [p](const seg::Image& img) { return seg::TaskAController::runAll(img, p); };
}

gui::Job TaskAPanel::selectedJob() const {
    const int m = method_->currentIndex();
    const int classes = classes_->value();
    seg::LocalThreshold::Params lp;
    lp.window = window_->value() | 1;
    lp.k = k_->value();
    lp.C = c_->value();

    return [=](const seg::Image& img) {
        std::vector<seg::NamedResult> out;
        auto add = [&](const char* tag, const seg::SegmenterBase& s) { out.push_back({tag, s.name(), s.run(img)}); };
        switch (m) {
            case OptimalGmm:  add("optimal_gmm", seg::OptimalThreshold(seg::OptimalThreshold::Mode::GaussianMixture)); break;
            case OptimalIter: add("optimal_iterative", seg::OptimalThreshold(seg::OptimalThreshold::Mode::IterativeMean)); break;
            case Otsu:        add("otsu", seg::OtsuThreshold()); break;
            case Spectral:    add("spectral", seg::SpectralThreshold(classes)); break;
            default: {
                seg::LocalThreshold::Params q = lp;
                q.method = m == LocalMean ? seg::LocalThreshold::Method::Mean
                         : m == LocalNiblack ? seg::LocalThreshold::Method::Niblack
                                             : seg::LocalThreshold::Method::Sauvola;
                add(m == LocalMean ? "local_mean" : m == LocalNiblack ? "local_niblack" : "local_sauvola",
                    seg::LocalThreshold(q));
            }
        }
        return out;
    };
}
