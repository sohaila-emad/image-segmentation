#include "common/ImageUtils.h"

#include <algorithm>
#include <cmath>

namespace seg {

Image toGray(const Image& src) {
    if (src.channels == 1) return src;
    Image out(src.width, src.height, 1);
    const size_t n = src.pixelCount();
    for (size_t i = 0; i < n; ++i) {
        const uint8_t* p = &src.data[i * size_t(src.channels)];
        out.data[i] = uint8_t((299 * p[0] + 587 * p[1] + 114 * p[2] + 500) / 1000);
    }
    return out;
}

Image boxBlur(const Image& src, int radius) {
    if (radius <= 0 || src.empty()) return src;
    const int w = src.width, h = src.height, C = src.channels;
    std::vector<float> tmp(src.data.size());

    // horizontal pass
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int x0 = std::max(0, x - radius), x1 = std::min(w - 1, x + radius);
            for (int c = 0; c < C; ++c) {
                float s = 0.f;
                for (int xx = x0; xx <= x1; ++xx) s += src.at(xx, y, c);
                tmp[(size_t(y) * w + x) * C + c] = s / float(x1 - x0 + 1);
            }
        }
    }
    // vertical pass
    Image out(w, h, C);
    for (int y = 0; y < h; ++y) {
        const int y0 = std::max(0, y - radius), y1 = std::min(h - 1, y + radius);
        for (int x = 0; x < w; ++x) {
            for (int c = 0; c < C; ++c) {
                float s = 0.f;
                for (int yy = y0; yy <= y1; ++yy) s += tmp[(size_t(yy) * w + x) * C + c];
                out.at(x, y, c) = uint8_t(std::lround(s / float(y1 - y0 + 1)));
            }
        }
    }
    return out;
}

LabelMap applyThresholds(const Image& gray, const std::vector<int>& thresholds) {
    LabelMap lm(gray.width, gray.height);
    lm.numLabels = int(thresholds.size()) + 1;
    int lut[256];
    for (int v = 0; v < 256; ++v) {
        int l = 0;
        for (int t : thresholds)
            if (v > t) ++l;
        lut[v] = l;
    }
    const size_t n = gray.pixelCount();
    for (size_t i = 0; i < n; ++i) lm.labels[i] = lut[gray.data[i * size_t(gray.channels)]];
    return lm;
}

Image labelsToGrayLevels(const LabelMap& lm) {
    Image out(lm.width, lm.height, 1);
    const int n = lm.numLabels;
    for (size_t i = 0; i < lm.labels.size(); ++i) {
        out.data[i] = n > 1 ? uint8_t(std::lround(lm.labels[i] * 255.0 / (n - 1))) : 0;
    }
    return out;
}

static void hsvToRgb(double h, double s, double v, uint8_t& r, uint8_t& g, uint8_t& b) {
    const double i = std::floor(h * 6.0);
    const double f = h * 6.0 - i;
    const double p = v * (1 - s), q = v * (1 - f * s), t = v * (1 - (1 - f) * s);
    double R = v, G = t, B = p;
    switch (int(i) % 6) {
        case 0: R = v; G = t; B = p; break;
        case 1: R = q; G = v; B = p; break;
        case 2: R = p; G = v; B = t; break;
        case 3: R = p; G = q; B = v; break;
        case 4: R = t; G = p; B = v; break;
        default: R = v; G = p; B = q; break;
    }
    r = uint8_t(std::lround(R * 255));
    g = uint8_t(std::lround(G * 255));
    b = uint8_t(std::lround(B * 255));
}

Image labelsToPalette(const LabelMap& lm) {
    Image out(lm.width, lm.height, 3);
    for (size_t i = 0; i < lm.labels.size(); ++i) {
        const int l = lm.labels[i];
        uint8_t r = 0, g = 0, b = 0;
        if (l >= 0) {
            // golden-ratio hue steps give well separated colours for consecutive labels
            const double hue = std::fmod(l * 0.61803398875, 1.0);
            hsvToRgb(hue, 0.65, 0.95, r, g, b);
        }
        out.data[i * 3 + 0] = r;
        out.data[i * 3 + 1] = g;
        out.data[i * 3 + 2] = b;
    }
    return out;
}

Image labelsToMeanColor(const Image& src, const LabelMap& lm) {
    const int C = src.channels;
    int n = lm.numLabels;
    for (int l : lm.labels) n = std::max(n, l + 1);
    std::vector<double> sum(size_t(n) * C, 0.0);
    std::vector<long long> cnt(size_t(n), 0);
    const size_t N = src.pixelCount();
    for (size_t i = 0; i < N; ++i) {
        const int l = lm.labels[i];
        ++cnt[l];
        for (int c = 0; c < C; ++c) sum[size_t(l) * C + c] += src.data[i * C + c];
    }
    Image out(src.width, src.height, C);
    for (size_t i = 0; i < N; ++i) {
        const int l = lm.labels[i];
        for (int c = 0; c < C; ++c)
            out.data[i * C + c] = cnt[l] ? uint8_t(std::lround(sum[size_t(l) * C + c] / double(cnt[l]))) : 0;
    }
    return out;
}

}  // namespace seg
