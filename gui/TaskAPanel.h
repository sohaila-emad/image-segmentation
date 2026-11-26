#pragma once
#include <QWidget>

#include "ImageConvert.h"
#include "task_a/TaskAController.h"

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QSpinBox;

// Controls for part (a): choose a thresholding method and its parameters.
class TaskAPanel : public QWidget {
    Q_OBJECT
public:
    explicit TaskAPanel(QWidget* parent = nullptr);

    // Snapshots of the current settings as self-contained jobs (safe to run on another thread).
    gui::Job selectedJob() const;
    gui::Job allJob() const;
    seg::TaskAParams params() const;

signals:
    void runRequested();
    void runAllRequested();

private:
    void updateEnabled();

    QComboBox* method_;
    QLabel* desc_;
    QSpinBox* classes_;
    QSpinBox* window_;
    QDoubleSpinBox* k_;
    QDoubleSpinBox* c_;
};
