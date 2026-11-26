#include "task_b/AgglomerativeSegmenter.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <queue>
#include <sstream>
#include <unordered_set>

#include "common/ImageUtils.h"
#include "common/Metrics.h"

namespace seg {

namespace {
struct Edge {
    double cost;
    int a, b;
    int va, vb;
    bool operator>(const Edge& o) const { return cost > o.cost; }
};
}  // namespace

SegmentationResult AgglomerativeSegmenter::run(const Image& input) const {
    Timer timer;
    SegmentationResult res;
    const int w = input.width, h = input.height, C = input.channels;
    const int N = w * h;

    const int maxInitial = 20000;
    const int b = p_.blockSize > 0 ? p_.blockSize
                                   : std::max(1, int(std::ceil(std::sqrt(double(N) / maxInitial))));
    const int bx = (w + b - 1) / b, by = (h + b - 1) / b;
    const int R = bx * by;

    std::vector<long long> cnt(size_t(R), 0);
    std::vector<double> sum(size_t(R) * 3, 0.0);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int r = (y / b) * bx + x / b;
            ++cnt[r];
            for (int c = 0; c < C; ++c) sum[size_t(r) * 3 + c] += input.at(x, y, c);
        }
    }

    std::vector<std::unordered_set<int>> adj(static_cast<size_t>(R));
    for (int j = 0; j < by; ++j) {
        for (int i = 0; i < bx; ++i) {
            const int r = j * bx + i;
            if (i + 1 < bx) { adj[r].insert(r + 1); adj[r + 1].insert(r); }
            if (j + 1 < by) { adj[r].insert(r + bx); adj[r + bx].insert(r); }
        }
    }

    auto ward = [&](int a, int bb) {
        double d = 0.0;
        for (int c = 0; c < C; ++c) {
            const double m = sum[size_t(a) * 3 + c] / double(cnt[a]) - sum[size_t(bb) * 3 + c] / double(cnt[bb]);
            d += m * m;
        }
        return d * double(cnt[a]) * double(cnt[bb]) / double(cnt[a] + cnt[bb]);
    };

    std::vector<int> ver(size_t(R), 0), parent(static_cast<size_t>(R));
    std::vector<char> alive(size_t(R), 1);
    std::iota(parent.begin(), parent.end(), 0);
    std::priority_queue<Edge, std::vector<Edge>, std::greater<Edge>> pq;
    for (int r = 0; r < R; ++r)
        for (int nb : adj[r])
            if (nb > r) pq.push({ward(r, nb), r, nb, 0, 0});

    const int target = std::max(1, p_.numClusters);
    int aliveCount = R;
    while (aliveCount > target && !pq.empty()) {
        const Edge e = pq.top();
        pq.pop();
        if (!alive[e.a] || !alive[e.b] || ver[e.a] != e.va || ver[e.b] != e.vb) continue;
        const int a = e.a, bb = e.b;  // merge bb into a
        parent[bb] = a;
        alive[bb] = 0;
        cnt[a] += cnt[bb];
        for (int c = 0; c < 3; ++c) sum[size_t(a) * 3 + c] += sum[size_t(bb) * 3 + c];
        ++ver[a];
        --aliveCount;
        adj[a].erase(bb);
        for (int nb : adj[bb]) {
            adj[nb].erase(bb);
            if (nb != a) { adj[nb].insert(a); adj[a].insert(nb); }
        }
        adj[bb].clear();
        for (int nb : adj[a]) pq.push({ward(a, nb), a, nb, ver[a], ver[nb]});
    }

    auto find = [&](int x) {
        int r = x;
        while (parent[r] != r) r = parent[r];
        while (parent[x] != r) { const int nx = parent[x]; parent[x] = r; x = nx; }
        return r;
    };

    // compact labels
    std::vector<int> remap(size_t(R), -1);
    int K = 0;
    res.labels = LabelMap(w, h);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int root = find((y / b) * bx + x / b);
            if (remap[root] < 0) remap[root] = K++;
            res.labels.at(x, y) = remap[root];
        }
    }
    res.labels.numLabels = K;

    // border refinement: move border pixels to the closest adjacent region (means kept fixed per pass)
    for (int it = 0; it < p_.refineIterations && K > 1; ++it) {
        std::vector<double> mean(size_t(K) * 3, 0.0), cn(size_t(K), 0.0);
        for (int i = 0; i < N; ++i) {
            const int l = res.labels.labels[i];
            cn[l] += 1.0;
            for (int c = 0; c < C; ++c) mean[size_t(l) * 3 + c] += input.data[size_t(i) * C + c];
        }
        for (int l = 0; l < K; ++l)
            if (cn[l] > 0) for (int c = 0; c < 3; ++c) mean[size_t(l) * 3 + c] /= cn[l];
        auto d2 = [&](int i, int l) {
            double d = 0.0;
            for (int c = 0; c < C; ++c) {
                const double t = double(input.data[size_t(i) * C + c]) - mean[size_t(l) * 3 + c];
                d += t * t;
            }
            return d;
        };
        std::vector<int> next = res.labels.labels;
        int moved = 0;
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                const int i = y * w + x;
                const int own = res.labels.labels[i];
                int best = own;
                double bd = d2(i, own);
                const int nbs[4] = {x > 0 ? i - 1 : -1, x + 1 < w ? i + 1 : -1, y > 0 ? i - w : -1, y + 1 < h ? i + w : -1};
                for (int q : nbs) {
                    if (q < 0) continue;
                    const int l = res.labels.labels[q];
                    if (l == own) continue;
                    const double d = d2(i, l);
                    if (d < bd) { bd = d; best = l; }
                }
                if (best != own) { next[i] = best; ++moved; }
            }
        }
        res.labels.labels.swap(next);
        if (moved == 0) break;
    }

    res.visual = labelsToMeanColor(input, res.labels);
    res.elapsedMs = timer.elapsedMs();
    std::ostringstream os;
    os << R << " initial blocks (" << b << "x" << b << ") merged into " << K << " regions";
    res.info = os.str();
    return res;
}

}  // namespace seg
