#pragma once
#include <QColor>
#include <QString>
#include <QVector>
#include <QWidget>
#include <vector>

struct ThresholdMarker {
    QString label;
    QColor color;
    std::vector<int> values;
};

// 256-bin gray-level histogram (sqrt scale so a huge black background does not hide the rest)
// with vertical lines for the thresholds chosen by each method.
class HistogramWidget : public QWidget {
    Q_OBJECT
public:
    explicit HistogramWidget(QWidget* parent = nullptr);

    void setHistogram(const std::vector<double>& hist);
    void setMarkers(const QVector<ThresholdMarker>& markers);
    QSize minimumSizeHint() const override { return QSize(300, 120); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::vector<double> hist_;
    QVector<ThresholdMarker> markers_;
};
