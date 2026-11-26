#include "common/RegionUtils.h"

#include <algorithm>
#include <limits>
#include <numeric>
#include <unordered_set>
#include <vector>

namespace seg {

int relabelConnected(LabelMap& lm) {
    const int w = lm.width, h = lm.height, N = w * h;
    std::vector<int> out(size_t(N), -1);
    std::vector<int> stack;
    int next = 0;
    for (int s = 0; s < N; ++s) {
        if (out[s] != -1) continue;
        const int lab = lm.labels[s];
        out[s] = next;
        stack.push_back(s);
        while (!stack.empty()) {
            const int p = stack.back();
            stack.pop_back();
            const int x = p % w, y = p / w;
            auto tryPush = [&](int q) {
                if (out[q] == -1 && lm.labels[q] == lab) {
                    out[q] = next;
                    stack.push_back(q);
                }
            };
            if (x > 0) tryPush(p - 1);
            if (x + 1 < w) tryPush(p + 1);
            if (y > 0) tryPush(p - w);
            if (y + 1 < h) tryPush(p + w);
        }
        ++next;
    }
    lm.labels.swap(out);
    lm.numLabels = next;
    return next;
}

void mergeSmallRegions(LabelMap& lm, const Image& img, int minSize) {
    const int n = lm.numLabels;
    if (n <= 1 || minSize <= 1) return;
    const int w = lm.width, h = lm.height, C = img.channels;

    // per-region statistics + adjacency
    std::vector<double> sum(size_t(n) * 3, 0.0);
    std::vector<long long> cnt(size_t(n), 0);
    std::vector<std::unordered_set<int>> adj(static_cast<size_t>(n));
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t i = size_t(y) * w + x;
            const int a = lm.labels[i];
            ++cnt[a];
            for (int c = 0; c < C; ++c) sum[size_t(a) * 3 + c] += img.data[i * C + c];
            if (x + 1 < w) {
                const int b = lm.labels[i + 1];
                if (a != b) { adj[a].insert(b); adj[b].insert(a); }
            }
            if (y + 1 < h) {
                const int b = lm.labels[i + w];
                if (a != b) { adj[a].insert(b); adj[b].insert(a); }
            }
        }
    }

    std::vector<int> parent(static_cast<size_t>(n));
    std::iota(parent.begin(), parent.end(), 0);
    auto find = [&](int x) {
        int r = x;
        while (parent[r] != r) r = parent[r];
        while (parent[x] != r) { const int nx = parent[x]; parent[x] = r; x = nx; }
        return r;
    };
    auto dist2 = [&](int a, int b) {
        double d = 0.0;
        for (int c = 0; c < C; ++c) {
            const double m = sum[size_t(a) * 3 + c] / double(cnt[a]) - sum[size_t(b) * 3 + c] / double(cnt[b]);
            d += m * m;
        }
        return d;
    };

    for (int pass = 0; pass < 10; ++pass) {
        std::vector<int> small;
        for (int i = 0; i < n; ++i)
            if (parent[i] == i && cnt[i] < minSize) small.push_back(i);
        if (small.empty()) break;
        std::sort(small.begin(), small.end(), [&](int a, int b) { return cnt[a] < cnt[b]; });

        bool changed = false;
        for (int r : small) {
            if (find(r) != r || cnt[r] >= minSize) continue;
            int best = -1;
            double bestD = std::numeric_limits<double>::max();
            for (int nb : adj[r]) {
                const int nr = find(nb);
                if (nr == r) continue;
                const double d = dist2(r, nr);
                if (d < bestD) { bestD = d; best = nr; }
            }
            if (best < 0) continue;  // isolated region (whole image is one region)
            parent[r] = best;
            cnt[best] += cnt[r];
            for (int c = 0; c < 3; ++c) sum[size_t(best) * 3 + c] += sum[size_t(r) * 3 + c];
            for (int nb : adj[r]) {
                const int nr = find(nb);
                if (nr == best || nr == r) continue;
                adj[best].insert(nr);
                adj[nr].insert(best);
            }
            adj[r].clear();
            changed = true;
        }
        if (!changed) break;
    }

    // compact renumbering
    std::vector<int> remap(size_t(n), -1);
    int m = 0;
    for (int& l : lm.labels) {
        const int r = find(l);
        if (remap[r] < 0) remap[r] = m++;
        l = remap[r];
    }
    lm.numLabels = m;
}

}  // namespace seg
