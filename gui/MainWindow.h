#pragma once
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QImage>
#include <QMainWindow>
#include <QString>
#include <vector>

#include "common/Image.h"
#include "common/SegmenterBase.h"
#include "ImageConvert.h"

class QCheckBox;
class QGridLayout;
class QTabWidget;
class QWidget;
class QAction;
class HistogramWidget;
class TaskAPanel;
class TaskBPanel;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow();

    // Used by the offscreen smoke test / for scripting.
    bool loadImageFile(const QString& path);
    void runAllForCurrentTab() { runAll(); }
    void setThemeByName(const QString& name);

protected:
    void dragEnterEvent(QDragEnterEvent* e) override;
    void dropEvent(QDropEvent* e) override;

private slots:
    void openImage();
    void saveAllResults();
    void batchExport();
    void runSelected();
    void runAll();

private:
    void startJob(const gui::Job& job, bool taskA);
    void rebuildViews();
    void updateHistogram();
    void setBusy(bool busy);
    QImage displayImage(const seg::NamedResult& r) const;

    QTabWidget* tabs_ = nullptr;
    TaskAPanel* panelA_ = nullptr;
    TaskBPanel* panelB_ = nullptr;
    QCheckBox* colourLabels_ = nullptr;
    QWidget* viewArea_ = nullptr;
    QGridLayout* grid_ = nullptr;
    HistogramWidget* histogram_ = nullptr;
    QAction* openAct_ = nullptr;
    QAction* saveAct_ = nullptr;
    QAction* batchAct_ = nullptr;
    QAction* runAct_ = nullptr;
    QAction* runAllAct_ = nullptr;

    QString imagePath_;
    QImage originalQ_;
    seg::Image original_;
    std::vector<seg::NamedResult> results_;
    bool resultsAreTaskA_ = true;
    bool busy_ = false;
};
