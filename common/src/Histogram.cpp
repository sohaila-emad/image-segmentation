#include "common/Histogram.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "common/ImageUtils.h"

namespace seg {

std::vector<double> computeHistogram(const Image& img) {
    std::vector<double> hist(256, 0.0);
    if (img.empty()) return hist;
    const Image gray = toGray(img);
    for (uint8_t v : gray.data) hist[v] += 1.0;
    return hist;
}

std::vector<double> normalizeHistogram(const std::vector<double>& hist) {
    double total = 0.0;
    for (double v : hist) total += v;
    std::vector<double> p(hist.size(), 0.0);
    if (total <= 0.0) return p;
    for (size_t i = 0; i < hist.size(); ++i) p[i] = hist[i] / total;
    return p;
}

std::vector<double> smoothHistogram(const std::vector<double>& hist, int radius, int passes) {
    std::vector<double> cur = hist;
    const int n = int(hist.size());
    for (int pass = 0; pass < passes; ++pass) {
        std::vector<double> next(n, 0.0);
        for (int i = 0; i < n; ++i) {
            const int a = std::max(0, i - radius), b = std::min(n - 1, i + radius);
            double s = 0.0;
            for (int j = a; j <= b; ++j) s += cur[j];
            next[i] = s / double(b - a + 1);
        }
        cur.swap(next);
    }
    return cur;
}

std::vector<int> findLocalMaxima(const std::vector<double>& hist, int minDistance,
                                 double minHeightFraction) {
    const int n = int(hist.size());
    double gmax = 0.0;
    for (double v : hist) gmax = std::max(gmax, v);

    std::vector<int> cand;
    for (int i = 0; i < n; ++i) {
        const double left = i > 0 ? hist[i - 1] : -1.0;       // border counts as a drop
        const double right = i + 1 < n ? hist[i + 1] : -1.0;
        if (hist[i] > 0.0 && hist[i] >= left && hist[i] > right && hist[i] >= minHeightFraction * gmax)
            cand.push_back(i);
    }
    std::sort(cand.begin(), cand.end(), [&](int a, int b) { return hist[a] > hist[b]; });

    std::vector<int> accepted;
    for (int c : cand) {
        bool ok = true;
        for (int a : accepted)
            if (std::abs(a - c) < minDistance) { ok = false; break; }
        if (ok) accepted.push_back(c);
    }
    return accepted;
}

}  // namespace seg
