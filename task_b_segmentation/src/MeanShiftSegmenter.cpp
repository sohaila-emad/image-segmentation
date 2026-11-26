#include "task_b/MeanShiftSegmenter.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <sstream>

#include "common/ImageUtils.h"
#include "common/Metrics.h"
#include "common/Parallel.h"
#include "common/RegionUtils.h"

namespace seg {

SegmentationResult MeanShiftSegmenter::run(const Image& input) const {
    Timer timer;
    SegmentationResult res;
    const int w = input.width, h = input.height, C = input.channels;
    const int hs = std::max(1, p_.hs);
    const float hs2 = float(hs) * float(hs);
    const float hr2 = float(p_.hr * p_.hr);

    Image filtered(w, h, C);
    parallelFor(h, [&](int y) {
        for (int x = 0; x < w; ++x) {
            float cx = float(x), cy = float(y);
            float col[3] = {0, 0, 0};
            for (int c = 0; c < C; ++c) col[c] = input.at(x, y, c);

            for (int it = 0; it < p_.maxIter; ++it) {
                const int ix = int(std::lround(cx)), iy = int(std::lround(cy));
                const int x0 = std::max(0, ix - hs), x1 = std::min(w - 1, ix + hs);
                const int y0 = std::max(0, iy - hs), y1 = std::min(h - 1, iy + hs);
                float sx = 0, sy = 0, sc[3] = {0, 0, 0};
                int n = 0;
                for (int yy = y0; yy <= y1; ++yy) {
                    const float dy = float(yy - iy);
                    for (int xx = x0; xx <= x1; ++xx) {
                        const float dx = float(xx - ix);
                        if (dx * dx + dy * dy > hs2) continue;
                        const uint8_t* p = input.ptr(xx, yy);
                        float dc = 0.f;
                        for (int c = 0; c < C; ++c) { const float t = float(p[c]) - col[c]; dc += t * t; }
                        if (dc > hr2) continue;
                        sx += float(xx); sy += float(yy);
                        for (int c = 0; c < C; ++c) sc[c] += float(p[c]);
                        ++n;
                    }
                }
                if (n == 0) break;
                const float inv = 1.f / float(n);
                const float nx = sx * inv, ny = sy * inv;
                float shift = (nx - cx) * (nx - cx) + (ny - cy) * (ny - cy);
                for (int c = 0; c < C; ++c) {
                    const float nc = sc[c] * inv;
                    shift += (nc - col[c]) * (nc - col[c]);
                    col[c] = nc;
                }
                cx = nx; cy = ny;
                if (shift < 0.3f) break;
            }
            for (int c = 0; c < C; ++c)
                filtered.at(x, y, c) = uint8_t(std::max(0, std::min(255, int(std::lround(col[c])))));
        }
    }, 4);

    // join neighbouring pixels whose modes are close
    const int N = w * h;
    std::vector<int> parent(static_cast<size_t>(N));
    std::iota(parent.begin(), parent.end(), 0);
    auto find = [&](int x) {
        int r = x;
        while (parent[r] != r) r = parent[r];
        while (parent[x] != r) { const int nx = parent[x]; parent[x] = r; x = nx; }
        return r;
    };
    const double joinD2 = (p_.hr * 0.5) * (p_.hr * 0.5);
    auto close = [&](int a, int b) {
        double d = 0.0;
        for (int c = 0; c < C; ++c) {
            const double t = double(filtered.data[size_t(a) * C + c]) - double(filtered.data[size_t(b) * C + c]);
            d += t * t;
        }
        return d <= joinD2;
    };
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int i = y * w + x;
            if (x + 1 < w && close(i, i + 1)) parent[find(i)] = find(i + 1);
            if (y + 1 < h && close(i, i + w)) parent[find(i)] = find(i + w);
        }
    }
    LabelMap lm(w, h);
    std::vector<int> remap(size_t(N), -1);
    int n = 0;
    for (int i = 0; i < N; ++i) {
        const int r = find(i);
        if (remap[r] < 0) remap[r] = n++;
        lm.labels[i] = remap[r];
    }
    lm.numLabels = n;
    const int before = n;
    mergeSmallRegions(lm, filtered, p_.minRegion);

    res.labels = lm;
    res.visual = labelsToMeanColor(filtered, lm);
    res.elapsedMs = timer.elapsedMs();
    std::ostringstream os;
    os << "hs=" << hs << ", hr=" << p_.hr << ": " << before << " modes -> " << lm.numLabels << " regions";
    res.info = os.str();
    return res;
}

}  // namespace seg
