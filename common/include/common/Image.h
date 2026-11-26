#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace seg {

// Plain 8-bit image with interleaved channels (1 = gray, 3 = RGB).
// No Qt / OpenCV here on purpose: the core algorithms only know this type.
struct Image {
    int width = 0;
    int height = 0;
    int channels = 1;
    std::vector<uint8_t> data;

    Image() = default;
    Image(int w, int h, int c, uint8_t fill = 0)
        : width(w), height(h), channels(c), data(size_t(w) * size_t(h) * size_t(c), fill) {}

    bool empty() const { return data.empty(); }
    size_t pixelCount() const { return size_t(width) * size_t(height); }

    uint8_t* ptr(int x, int y) { return &data[(size_t(y) * width + x) * channels]; }
    const uint8_t* ptr(int x, int y) const { return &data[(size_t(y) * width + x) * channels]; }
    uint8_t& at(int x, int y, int c = 0) { return ptr(x, y)[c]; }
    uint8_t at(int x, int y, int c = 0) const { return ptr(x, y)[c]; }
};

// One integer label per pixel (row-major).
struct LabelMap {
    int width = 0;
    int height = 0;
    int numLabels = 0;
    std::vector<int> labels;

    LabelMap() = default;
    LabelMap(int w, int h) : width(w), height(h), labels(size_t(w) * size_t(h), 0) {}

    int& at(int x, int y) { return labels[size_t(y) * width + x]; }
    int at(int x, int y) const { return labels[size_t(y) * width + x]; }
};

}  // namespace seg
