#pragma once
#include <QImage>
#include <cstring>
#include <functional>
#include <vector>

#include "common/Image.h"
#include "common/SegmenterBase.h"

// Glue between Qt and the Qt-free core. Qt is only used to read/write image files and to show them.
namespace gui {

// A unit of work run on a background thread: input image -> one or more named results.
using Job = std::function<std::vector<seg::NamedResult>(const seg::Image&)>;

// Gray images become 1 channel, everything else 3 channels (RGB). Alpha is dropped.
inline seg::Image fromQImage(const QImage& src) {
    const QImage q = src.isGrayscale() ? src.convertToFormat(QImage::Format_Grayscale8)
                                       : src.convertToFormat(QImage::Format_RGB888);
    const int ch = q.format() == QImage::Format_Grayscale8 ? 1 : 3;
    seg::Image out(q.width(), q.height(), ch);
    for (int y = 0; y < q.height(); ++y)
        std::memcpy(out.ptr(0, y), q.constScanLine(y), size_t(q.width()) * size_t(ch));
    return out;
}

inline QImage toQImage(const seg::Image& img) {
    if (img.empty()) return QImage();
    QImage q(img.width, img.height, img.channels == 1 ? QImage::Format_Grayscale8 : QImage::Format_RGB888);
    for (int y = 0; y < img.height; ++y)
        std::memcpy(q.scanLine(y), img.ptr(0, y), size_t(img.width) * size_t(img.channels));
    return q;
}

}  // namespace gui
