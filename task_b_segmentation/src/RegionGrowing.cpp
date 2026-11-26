#include "task_b/RegionGrowing.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <numeric>
#include <queue>
#include <sstream>

#include "common/ImageUtils.h"
#include "common/Metrics.h"
#include "common/RegionUtils.h"

namespace seg {

SegmentationResult RegionGrowing::run(const Image& input) const {
    Timer timer;
    SegmentationResult res;
    const int w = input.width, h = input.height, C = input.channels;
    const int N = w * h;
    const Image src = boxBlur(input, p_.preBlurRadius);

    // gradient magnitude (central differences, summed over channels)
    std::vector<int> grad(size_t(N), 0);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int xl = std::max(0, x - 1), xr = std::min(w - 1, x + 1);
            const int yu = std::max(0, y - 1), yd = std::min(h - 1, y + 1);
            int g = 0;
            for (int c = 0; c < C; ++c)
                g += std::abs(int(src.at(xr, y, c)) - int(src.at(xl, y, c))) +
                     std::abs(int(src.at(x, yd, c)) - int(src.at(x, yu, c)));
            grad[size_t(y) * w + x] = g;
        }
    }
    std::vector<int> order(static_cast<size_t>(N));
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return grad[a] < grad[b]; });

    LabelMap lm(w, h);
    std::fill(lm.labels.begin(), lm.labels.end(), -1);
    const double tol2 = p_.tolerance * p_.tolerance;
    std::vector<int> queue;
    queue.reserve(static_cast<size_t>(N));
    int n = 0;
    // Seeds only come from fairly flat pixels. Pixels on strong edges are not seeds; they are
    // handed to the neighbouring region they resemble most in phase 2 below. Without this,
    // the thin transition band along every edge would turn into regions of its own.
    const int seedGradLimit = int(2.5 * p_.tolerance);
    std::vector<std::array<float, 3>> means;
    for (int seed : order) {
        if (lm.labels[seed] != -1) continue;
        if (n > 0 && grad[seed] > seedGradLimit) break;  // order is ascending: no flat pixels left
        queue.clear();
        queue.push_back(seed);
        lm.labels[seed] = n;
        double sum[3] = {0, 0, 0};
        for (int c = 0; c < C; ++c) sum[c] = src.data[size_t(seed) * C + c];
        long long cnt = 1;
        for (size_t head = 0; head < queue.size(); ++head) {
            const int p = queue[head];
            const int x = p % w, y = p / w;
            const int nbs[4] = {x > 0 ? p - 1 : -1, x + 1 < w ? p + 1 : -1, y > 0 ? p - w : -1, y + 1 < h ? p + w : -1};
            for (int q : nbs) {
                if (q < 0 || lm.labels[q] != -1) continue;
                double d2 = 0.0;
                for (int c = 0; c < C; ++c) {
                    const double d = double(src.data[size_t(q) * C + c]) - sum[c] / double(cnt);
                    d2 += d * d;
                }
                if (d2 <= tol2) {
                    lm.labels[q] = n;
                    for (int c = 0; c < C; ++c) sum[c] += src.data[size_t(q) * C + c];
                    ++cnt;
                    queue.push_back(q);
                }
            }
        }
        means.push_back({float(sum[0] / double(cnt)), float(sum[1] / double(cnt)), float(sum[2] / double(cnt))});
        ++n;
    }
    const int before = n;

    // Phase 2: assign every still-unlabelled pixel (edge pixels) by priority flooding:
    // the pixel closest in colour to an adjacent region's mean is added first.
    struct Cand {
        float d;
        int pix, region;
        bool operator>(const Cand& o) const { return d > o.d; }
    };
    std::priority_queue<Cand, std::vector<Cand>, std::greater<Cand>> pq;
    auto pushNeighbours = [&](int p, int region) {
        const int x = p % w, y = p / w;
        const int nbs[4] = {x > 0 ? p - 1 : -1, x + 1 < w ? p + 1 : -1, y > 0 ? p - w : -1, y + 1 < h ? p + w : -1};
        for (int q : nbs) {
            if (q < 0 || lm.labels[q] != -1) continue;
            float d = 0.f;
            for (int c = 0; c < C; ++c) {
                const float t = float(src.data[size_t(q) * C + c]) - means[size_t(region)][c];
                d += t * t;
            }
            pq.push({d, q, region});
        }
    };
    for (int p = 0; p < N; ++p)
        if (lm.labels[p] >= 0) pushNeighbours(p, lm.labels[p]);
    while (!pq.empty()) {
        const Cand c = pq.top();
        pq.pop();
        if (lm.labels[c.pix] != -1) continue;
        lm.labels[c.pix] = c.region;
        pushNeighbours(c.pix, c.region);
    }
    lm.numLabels = n;
    mergeSmallRegions(lm, src, p_.minRegion);

    res.labels = lm;
    res.visual = labelsToMeanColor(input, lm);
    res.elapsedMs = timer.elapsedMs();
    std::ostringstream os;
    os << before << " seeded regions -> " << lm.numLabels << " after merging small ones";
    res.info = os.str();
    return res;
}

}  // namespace seg
