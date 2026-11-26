#include "task_a/OptimalThreshold.h"

#include <algorithm>
#include <cmath>
#include <sstream>

#include "common/Histogram.h"
#include "common/ImageUtils.h"
#include "common/Metrics.h"

namespace seg {

std::string OptimalThreshold::name() const {
    return mode_ == Mode::GaussianMixture ? "Optimal (Gaussian mixture)" : "Optimal (iterative mean)";
}

int OptimalThreshold::iterativeMean(const std::vector<double>& hist) {
    double total = 0.0, weighted = 0.0;
    int lo = 255, hi = 0;
    for (int i = 0; i < 256; ++i) {
        total += hist[i];
        weighted += hist[i] * i;
        if (hist[i] > 0) { lo = std::min(lo, i); hi = std::max(hi, i); }
    }
    if (total <= 0.0 || lo >= hi) return lo;

    double t = weighted / total;  // start from the global mean
    for (int iter = 0; iter < 200; ++iter) {
        double n1 = 0, s1 = 0, n2 = 0, s2 = 0;
        for (int i = 0; i < 256; ++i) {
            if (i <= t) { n1 += hist[i]; s1 += hist[i] * i; }
            else        { n2 += hist[i]; s2 += hist[i] * i; }
        }
        const double m1 = n1 > 0 ? s1 / n1 : 0.0;
        const double m2 = n2 > 0 ? s2 / n2 : 255.0;
        const double nt = 0.5 * (m1 + m2);
        if (std::fabs(nt - t) < 0.5) { t = nt; break; }
        t = nt;
    }
    return int(std::lround(t));
}

int OptimalThreshold::gaussianMixture(const std::vector<double>& hist) {
    const std::vector<double> p = normalizeHistogram(hist);

    // initial guess from the iterative threshold
    const int t0 = iterativeMean(hist);
    double w[2] = {0, 0}, mu[2] = {0, 0}, var[2] = {1, 1};
    {
        double s[2] = {0, 0}, s2[2] = {0, 0};
        for (int i = 0; i < 256; ++i) {
            const int k = i <= t0 ? 0 : 1;
            w[k] += p[i];
            s[k] += p[i] * i;
            s2[k] += p[i] * i * double(i);
        }
        for (int k = 0; k < 2; ++k) {
            if (w[k] < 1e-6) return t0;  // histogram is basically unimodal
            mu[k] = s[k] / w[k];
            var[k] = std::max(4.0, s2[k] / w[k] - mu[k] * mu[k]);
        }
    }

    const double kTwoPi = 6.283185307179586;
    auto pdf = [&](int k, double x) {
        const double d = x - mu[k];
        return std::exp(-0.5 * d * d / var[k]) / std::sqrt(kTwoPi * var[k]);
    };

    for (int iter = 0; iter < 300; ++iter) {
        double nw[2] = {0, 0}, ns[2] = {0, 0}, ns2[2] = {0, 0};
        for (int i = 0; i < 256; ++i) {
            if (p[i] <= 0.0) continue;
            const double a = w[0] * pdf(0, i), b = w[1] * pdf(1, i);
            const double den = a + b;
            if (den < 1e-300) continue;
            const double r0 = a / den, r1 = 1.0 - r0;
            nw[0] += p[i] * r0;           nw[1] += p[i] * r1;
            ns[0] += p[i] * r0 * i;       ns[1] += p[i] * r1 * i;
        }
        double newMu[2], newVar[2], delta = 0.0;
        for (int k = 0; k < 2; ++k) {
            if (nw[k] < 1e-9) return t0;
            newMu[k] = ns[k] / nw[k];
        }
        for (int i = 0; i < 256; ++i) {
            if (p[i] <= 0.0) continue;
            const double a = w[0] * pdf(0, i), b = w[1] * pdf(1, i);
            const double den = a + b;
            if (den < 1e-300) continue;
            const double r0 = a / den, r1 = 1.0 - r0;
            ns2[0] += p[i] * r0 * (i - newMu[0]) * (i - newMu[0]);
            ns2[1] += p[i] * r1 * (i - newMu[1]) * (i - newMu[1]);
        }
        for (int k = 0; k < 2; ++k) {
            newVar[k] = std::max(4.0, ns2[k] / nw[k]);  // variance floor keeps the fit stable
            delta += std::fabs(newMu[k] - mu[k]);
            mu[k] = newMu[k];
            var[k] = newVar[k];
            w[k] = nw[k];
        }
        if (delta < 1e-4) break;
    }

    // threshold = first gray level between the two means where class 2 becomes more likely
    int lo = int(std::floor(std::min(mu[0], mu[1])));
    int hi = int(std::ceil(std::max(mu[0], mu[1])));
    const int dark = mu[0] < mu[1] ? 0 : 1;
    const int bright = 1 - dark;
    for (int g = std::max(0, lo); g <= std::min(255, hi); ++g) {
        if (w[bright] * pdf(bright, g) >= w[dark] * pdf(dark, g)) return std::max(0, g - 1);
    }
    return t0;
}

SegmentationResult OptimalThreshold::run(const Image& input) const {
    Timer timer;
    SegmentationResult r;
    const Image gray = toGray(input);
    const std::vector<double> hist = computeHistogram(gray);
    const int t = mode_ == Mode::GaussianMixture ? gaussianMixture(hist) : iterativeMean(hist);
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
