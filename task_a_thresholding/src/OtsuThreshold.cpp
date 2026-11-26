#include "task_a/OtsuThreshold.h"

#include <sstream>

#include "common/Histogram.h"
#include "common/ImageUtils.h"
#include "common/Metrics.h"

namespace seg {

int OtsuThreshold::compute(const std::vector<double>& hist) {
    const std::vector<double> p = normalizeHistogram(hist);
    double mG = 0.0;  // global mean
    for (int i = 0; i < 256; ++i) mG += i * p[i];

    double P1 = 0.0, m = 0.0;  // cumulative probability / cumulative mean up to k
    double bestVar = -1.0;
    double sumK = 0.0;
    int count = 0;
    for (int k = 0; k < 256; ++k) {
        P1 += p[k];
        m += k * p[k];
        if (P1 <= 1e-12 || P1 >= 1.0 - 1e-12) continue;
        const double num = mG * P1 - m;
        const double sigmaB2 = num * num / (P1 * (1.0 - P1));  // between-class variance
        if (sigmaB2 > bestVar + 1e-12) {
            bestVar = sigmaB2;
            sumK = k;
            count = 1;
        } else if (sigmaB2 > bestVar - 1e-12) {
            sumK += k;  // plateau of equal maxima: take the middle one (as in the book)
            ++count;
        }
    }
    return count ? int(sumK / count + 0.5) : 127;
}

SegmentationResult OtsuThreshold::run(const Image& input) const {
    Timer timer;
    SegmentationResult r;
    const Image gray = toGray(input);
    const int t = compute(computeHistogram(gray));
    r.thresholds = {t};
    r.labels = applyThresholds(gray, r.thresholds);
    r.visual = labelsToGrayLevels(r.labels);
    r.elapsedMs = timer.elapsedMs();
    std::ostringstream os;
    os << "T = " << t;
    r.info = os.str();
    return r;
}

}  // namespace seg
