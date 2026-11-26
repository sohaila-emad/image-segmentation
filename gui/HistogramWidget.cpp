#include "HistogramWidget.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>

#include "Theme.h"

HistogramWidget::HistogramWidget(QWidget* parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setMinimumHeight(140);
}

void HistogramWidget::setHistogram(const std::vector<double>& hist) {
    hist_ = hist;
    update();
}

void HistogramWidget::setMarkers(const QVector<ThresholdMarker>& markers) {
    markers_ = markers;
    update();
}

void HistogramWidget::paintEvent(QPaintEvent*) {
    const Theme& th = theme::current();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    QPainterPath bg;
    bg.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);
    p.fillPath(bg, th.viewBg);
    p.setRenderHint(QPainter::Antialiasing, false);

    const QRect plot = rect().adjusted(16, 28, -16, -26);
    p.setPen(th.viewText);
    QFont tf = font();
    tf.setBold(true);
    p.setFont(tf);
    p.drawText(QRect(16, 4, width() - 32, 22), Qt::AlignVCenter | Qt::AlignLeft,
               "Gray-level histogram  -  lines show where each method cuts");
    p.setFont(font());

    if (hist_.empty() || plot.width() < 20 || plot.height() < 20) return;

    const double mx = *std::max_element(hist_.begin(), hist_.end());
    const double barW = double(plot.width()) / 256.0;
    for (int i = 0; i < 256; ++i) {
        const double v = mx > 0 ? std::sqrt(hist_[size_t(i)] / mx) : 0.0;  // sqrt so a big black background doesn't hide the rest
        const double h = v * plot.height();
        p.fillRect(QRectF(plot.left() + i * barW, plot.bottom() - h, barW + 0.6, h), th.histBar);
    }

    p.setPen(th.viewMuted);
    for (int t = 0; t <= 255; t += 51) {
        const double x = plot.left() + (t + 0.5) * barW;
        p.drawLine(QPointF(x, plot.bottom()), QPointF(x, plot.bottom() + 4));
        p.drawText(QRectF(x - 20, plot.bottom() + 5, 40, 16), Qt::AlignCenter, QString::number(t));
    }
    p.drawLine(plot.bottomLeft(), plot.bottomRight());

    // threshold lines + legend
    int legendY = plot.top() + 2;
    const QFontMetrics fm(font());
    for (const ThresholdMarker& m : markers_) {
        QPen pen(m.color);
        pen.setWidth(2);
        p.setPen(pen);
        QString vals;
        for (size_t i = 0; i < m.values.size(); ++i) {
            const double x = plot.left() + (m.values[i] + 0.5) * barW;
            p.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
            vals += (i ? ", " : "") + QString::number(m.values[i]);
        }
        const QString line = m.label + ": " + vals;
        const int tw = fm.horizontalAdvance(line);
        p.fillRect(QRect(plot.right() - tw - 20, legendY + 2, 10, 10), m.color);
        p.setPen(th.viewText);
        p.drawText(QRect(plot.right() - tw - 6, legendY, tw + 6, 14), Qt::AlignVCenter | Qt::AlignLeft, line);
        legendY += 15;
    }
}
