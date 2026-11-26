#include "ImageViewer.h"

#include <QContextMenuEvent>
#include <QFileDialog>
#include <QFontMetrics>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <algorithm>

#include "Theme.h"

ImageViewer::ImageViewer(QWidget* parent) : QFrame(parent) {
    setFrameShape(QFrame::NoFrame);
    setMinimumSize(minimumSizeHint());
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setToolTip("Right-click to save this image");
}

void ImageViewer::setContent(const QString& title, const QImage& image, const QString& caption) {
    title_ = title;
    image_ = image;
    caption_ = caption;
    update();
}

void ImageViewer::paintEvent(QPaintEvent*) {
    const Theme& th = theme::current();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    QPainterPath bg;
    bg.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);
    p.fillPath(bg, th.viewBg);

    const QRect area = rect();
    const int titleH = 30, capH = caption_.isEmpty() ? 0 : 24;

    QFont f = font();
    f.setBold(true);
    f.setPointSizeF(f.pointSizeF() + 0.5);
    p.setFont(f);
    p.setPen(th.viewText);
    p.drawText(QRect(area.left() + 12, area.top() + 2, area.width() - 24, titleH), Qt::AlignVCenter | Qt::AlignLeft,
               QFontMetrics(f).elidedText(title_, Qt::ElideRight, area.width() - 24));

    if (capH) {
        QFont c = font();
        c.setPointSizeF(std::max(7.0, c.pointSizeF() - 1.0));
        p.setFont(c);
        p.setPen(th.viewMuted);
        p.drawText(QRect(area.left() + 12, area.bottom() - capH, area.width() - 24, capH), Qt::AlignVCenter | Qt::AlignLeft,
                   QFontMetrics(c).elidedText(caption_, Qt::ElideRight, area.width() - 24));
    }

    const QRect box = area.adjusted(10, titleH + 2, -10, -capH - 6);
    if (image_.isNull() || box.width() < 4 || box.height() < 4) return;

    const double s = std::min(double(box.width()) / image_.width(), double(box.height()) / image_.height());
    const int dw = std::max(1, int(image_.width() * s)), dh = std::max(1, int(image_.height() * s));
    const QRect target(box.left() + (box.width() - dw) / 2, box.top() + (box.height() - dh) / 2, dw, dh);
    p.setRenderHint(QPainter::SmoothPixmapTransform, s < 1.0);  // crisp pixels when zooming in
    p.drawImage(target, image_);
}

void ImageViewer::contextMenuEvent(QContextMenuEvent* event) {
    if (image_.isNull()) return;
    QMenu menu(this);
    QAction* save = menu.addAction("Save this image as...");
    if (menu.exec(event->globalPos()) != save) return;

    QString base = title_;
    base.replace(QRegularExpression("[^A-Za-z0-9]+"), "_");
    const QString path = QFileDialog::getSaveFileName(this, "Save image", base + ".png",
                                                      "PNG (*.png);;JPEG (*.jpg);;BMP (*.bmp)");
    if (path.isEmpty()) return;
    if (!image_.save(path)) QMessageBox::warning(this, "Save failed", "Could not write " + path);
}
