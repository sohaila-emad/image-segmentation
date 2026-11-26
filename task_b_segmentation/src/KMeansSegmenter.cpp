#include "task_b/KMeansSegmenter.h"

#include <algorithm>
#include <limits>
#include <numeric>
#include <random>
#include <sstream>

#include "common/ImageUtils.h"
#include "common/Metrics.h"
#include "common/Parallel.h"

namespace seg {

SegmentationResult KMeansSegmenter::run(const Image& input) const {
    Timer timer;
    SegmentationResult res;
    const int w = input.width, h = input.height, C = input.channels;
    const int N = w * h;
    const bool spatial = p_.spatialWeight > 0.0;
    const int D = C + (spatial ? 2 : 0);
    const int K = std::max(1, std::min(p_.k, N));

    std::vector<float> f(size_t(N) * D);
    const float sc = float(p_.spatialWeight * 255.0 / std::max(w, h));
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t i = size_t(y) * w + x;
            for (int c = 0; c < C; ++c) f[i * D + c] = input.at(x, y, c);
            if (spatial) {
                f[i * D + C] = x * sc;
                f[i * D + C + 1] = y * sc;
            }
        }
    }

    auto dist2 = [&](const float* a, const float* b) {
        float d = 0.f;
        for (int c = 0; c < D; ++c) { const float t = a[c] - b[c]; d += t * t; }
        return d;
    };

    // ---- k-means++ seeding ----
    std::mt19937 rng(p_.seed);
    std::vector<float> centers(size_t(K) * D);
    {
        const size_t first = rng() % size_t(N);
        std::copy(&f[first * D], &f[first * D] + D, &centers[0]);
        std::vector<double> d2(size_t(N), std::numeric_limits<double>::max());
        for (int c = 1; c < K; ++c) {
            double total = 0.0;
            const float* last = &centers[size_t(c - 1) * D];
            for (int i = 0; i < N; ++i) {
                d2[i] = std::min(d2[i], double(dist2(&f[size_t(i) * D], last)));
                total += d2[i];
            }
            size_t pick = size_t(N - 1);
            if (total > 0.0) {
                const double r = std::uniform_real_distribution<double>(0.0, total)(rng);
                double acc = 0.0;
                for (int i = 0; i < N; ++i) {
                    acc += d2[i];
                    if (acc >= r) { pick = size_t(i); break; }
                }
            }
            std::copy(&f[pick * D], &f[pick * D] + D, &centers[size_t(c) * D]);
        }
    }

    // ---- Lloyd iterations ----
    std::vector<int> label(size_t(N), 0);
    std::vector<float> mind(size_t(N), 0.f);
    std::vector<int> rowChanged(size_t(h), 0);
    int iterations = 0;
    double inertia = 0.0;
    for (int iter = 0; iter < p_.maxIter; ++iter) {
        iterations = iter + 1;
        parallelFor(h, [&](int y) {
            int changed = 0;
            for (int x = 0; x < w; ++x) {
                const size_t i = size_t(y) * w + x;
                const float* px = &f[i * D];
                int best = 0;
                float bd = dist2(px, &centers[0]);
                for (int k = 1; k < K; ++k) {
                    const float d = dist2(px, &centers[size_t(k) * D]);
                    if (d < bd) { bd = d; best = k; }
                }
                if (label[i] != best) ++changed;
                label[i] = best;
                mind[i] = bd;
            }
            rowChanged[y] = changed;
        }, 4);
        const long long totalChanged = std::accumulate(rowChanged.begin(), rowChanged.end(), 0LL);
        inertia = 0.0;
        for (float d : mind) inertia += d;
        if (iter > 0 && totalChanged == 0) break;

        std::vector<double> sum(size_t(K) * D, 0.0);
        std::vector<long long> cnt(size_t(K), 0);
        for (int i = 0; i < N; ++i) {
            const int k = label[i];
            ++cnt[k];
            for (int c = 0; c < D; ++c) sum[size_t(k) * D + c] += f[size_t(i) * D + c];
        }
        for (int k = 0; k < K; ++k) {
            if (cnt[k] == 0) {  // empty cluster: restart it at the worst-fitting pixel
                const int worst = int(std::max_element(mind.begin(), mind.end()) - mind.begin());
                std::copy(&f[size_t(worst) * D], &f[size_t(worst) * D] + D, &centers[size_t(k) * D]);
                mind[worst] = 0.f;
            } else {
                for (int c = 0; c < D; ++c) centers[size_t(k) * D + c] = float(sum[size_t(k) * D + c] / double(cnt[k]));
            }
        }
    }

    // order clusters from dark to bright so label numbering is stable and meaningful
    std::vector<int> order(static_cast<size_t>(K));
    std::iota(order.begin(), order.end(), 0);
    auto lum = [&](int k) {
        float s = 0.f;
        for (int c = 0; c < C; ++c) s += centers[size_t(k) * D + c];
        return s / float(C);
    };
    std::sort(order.begin(), order.end(), [&](int a, int b) { return lum(a) < lum(b); });
    std::vector<int> remap(static_cast<size_t>(K));
    for (int i = 0; i < K; ++i) remap[order[i]] = i;

    res.labels = LabelMap(w, h);
    res.labels.numLabels = K;
    for (int i = 0; i < N; ++i) res.labels.labels[i] = remap[label[i]];
    res.visual = labelsToMeanColor(input, res.labels);
    res.elapsedMs = timer.elapsedMs();
    std::ostringstream os;
    os << "k=" << K << ", " << iterations << " iterations, inertia " << inertia;
    res.info = os.str();
    return res;
}

}  // namespace seg
