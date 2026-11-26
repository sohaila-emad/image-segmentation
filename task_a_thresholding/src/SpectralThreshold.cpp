#include "task_a/SpectralThreshold.h"

#include <algorithm>
#include <limits>
#include <sstream>

#include "common/Histogram.h"
#include "common/ImageUtils.h"
#include "common/Metrics.h"

namespace seg {

std::vector<int> SpectralThreshold::compute(const std::vector<double>& hist, int K) {
    const int L = 256;
    const std::vector<double> p = normalizeHistogram(hist);

    // prefix sums: P[i] = sum_{g<i} p, S[i] = sum_{g<i} g*p
    std::vector<double> P(L + 1, 0.0), S(L + 1, 0.0);
    for (int g = 0; g < L; ++g) {
        P[g + 1] = P[g] + p[g];
        S[g + 1] = S[g] + g * p[g];
    }
    // value of one class covering gray levels [a, b]  (sum of g*p)^2 / (sum of p)
    auto cost = [&](int a, int b) {
        const double pw = P[b + 1] - P[a];
        if (pw <= 1e-15) return 0.0;
        const double s = S[b + 1] - S[a];
        return s * s / pw;
    };

    K = std::max(2, std::min(K, L));
    const double NEG = -std::numeric_limits<double>::infinity();
    // best[k][j] : max total value splitting levels [0..j] into k classes
    std::vector<std::vector<double>> best(K + 1, std::vector<double>(L, NEG));
    std::vector<std::vector<int>> from(K + 1, std::vector<int>(L, -1));
    for (int j = 0; j < L; ++j) best[1][j] = cost(0, j);
    for (int k = 2; k <= K; ++k) {
        for (int j = k - 1; j < L; ++j) {
            for (int i = k - 2; i < j; ++i) {  // last class = [i+1 .. j]
                if (best[k - 1][i] == NEG) continue;
                const double v = best[k - 1][i] + cost(i + 1, j);
                if (v > best[k][j]) { best[k][j] = v; from[k][j] = i; }
            }
        }
    }

    std::vector<int> th;
    int j = L - 1;
    for (int k = K; k >= 2; --k) {
        const int i = from[k][j];
        th.push_back(i);  // class boundary: levels <= i belong to lower classes
        j = i;
    }
    std::sort(th.begin(), th.end());
    return th;
}

SegmentationResult SpectralThreshold::run(const Image& input) const {
    Timer timer;
    SegmentationResult r;
    const Image gray = toGray(input);
    r.thresholds = compute(computeHistogram(gray), classes_);
    r.labels = applyThresholds(gray, r.thresholds);
    r.visual = labelsToGrayLevels(r.labels);
    r.elapsedMs = timer.elapsedMs();
    std::ostringstream os;
    os << "T = ";
    for (size_t i = 0; i < r.thresholds.size(); ++i) os << (i ? ", " : "") << r.thresholds[i];
    r.info = os.str();
    return r;
}

}  // namespace seg
