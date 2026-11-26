#include "task_a/LocalThreshold.h"

#include <algorithm>
#include <cmath>
#include <sstream>

#include "common/ImageUtils.h"
#include "common/Metrics.h"

namespace seg {

std::string LocalThreshold::name() const {
    const char* m = p_.method == Method::Mean ? "mean" : p_.method == Method::Niblack ? "Niblack" : "Sauvola";
    return std::string("Local (") + m + ", " + std::to_string(p_.window) + "x" + std::to_string(p_.window) + ")";
}

SegmentationResult LocalThreshold::run(const Image& input) const {
    Timer timer;
    SegmentationResult r;
    const Image gray = toGray(input);
    const int w = gray.width, h = gray.height;
    const int rad = std::max(1, p_.window / 2);

    // integral images with one extra row/column of zeros
    const int W = w + 1;
    std::vector<double> I1(size_t(W) * (h + 1), 0.0), I2(size_t(W) * (h + 1), 0.0);
    for (int y = 0; y < h; ++y) {
        double rowSum = 0.0, rowSq = 0.0;
        for (int x = 0; x < w; ++x) {
            const double v = gray.at(x, y);
            rowSum += v;
            rowSq += v * v;
            I1[size_t(y + 1) * W + x + 1] = I1[size_t(y) * W + x + 1] + rowSum;
            I2[size_t(y + 1) * W + x + 1] = I2[size_t(y) * W + x + 1] + rowSq;
        }
    }
    auto boxSum = [&](const std::vector<double>& I, int x0, int y0, int x1, int y1) {
        return I[size_t(y1 + 1) * W + x1 + 1] - I[size_t(y0) * W + x1 + 1] -
               I[size_t(y1 + 1) * W + x0] + I[size_t(y0) * W + x0];
    };

    r.labels = LabelMap(w, h);
    r.labels.numLabels = 2;
    for (int y = 0; y < h; ++y) {
        const int y0 = std::max(0, y - rad), y1 = std::min(h - 1, y + rad);
        for (int x = 0; x < w; ++x) {
            const int x0 = std::max(0, x - rad), x1 = std::min(w - 1, x + rad);
            const double n = double(x1 - x0 + 1) * double(y1 - y0 + 1);
            const double mean = boxSum(I1, x0, y0, x1, y1) / n;
            const double var = std::max(0.0, boxSum(I2, x0, y0, x1, y1) / n - mean * mean);
            const double sd = std::sqrt(var);
            double T = mean;
            switch (p_.method) {
                case Method::Mean:    T = mean - p_.C; break;
                case Method::Niblack: T = mean + p_.k * sd; break;
                case Method::Sauvola: T = mean * (1.0 + p_.k * (sd / 128.0 - 1.0)); break;
            }
            r.labels.at(x, y) = gray.at(x, y) > T ? 1 : 0;
        }
    }
    r.visual = labelsToGrayLevels(r.labels);
    r.elapsedMs = timer.elapsedMs();
    std::ostringstream os;
    os << "window " << p_.window << "x" << p_.window;
    r.info = os.str();
    return r;
}

}  // namespace seg
