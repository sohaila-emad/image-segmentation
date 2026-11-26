#pragma once
#include <QWidget>

#include "ImageConvert.h"
#include "task_b/TaskBController.h"

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QSpinBox;

// Controls for part (b): choose an unsupervised segmentation method and its parameters.
class TaskBPanel : public QWidget {
    Q_OBJECT
public:
    explicit TaskBPanel(QWidget* parent = nullptr);

    gui::Job selectedJob() const;
    gui::Job allJob() const;
    seg::TaskBParams params() const;

signals:
    void runRequested();
    void runAllRequested();

private:
    void updateEnabled();

    QComboBox* method_;
    QLabel* desc_;
    QSpinBox* k_;
    QDoubleSpinBox* spatial_;
    QDoubleSpinBox* tolerance_;
    QSpinBox* minRegion_;
    QSpinBox* clusters_;
    QSpinBox* hs_;
    QDoubleSpinBox* hr_;
};
