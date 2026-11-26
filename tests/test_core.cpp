// Quick sanity tests for the core algorithms (no Qt needed).
// Builds synthetic images with known structure and checks the results.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>

#include "common/Histogram.h"
#include "common/ImageIO.h"
#include "common/ImageUtils.h"
#include "task_a/LocalThreshold.h"
#include "task_a/OptimalThreshold.h"
#include "task_a/OtsuThreshold.h"
#include "task_a/SpectralThreshold.h"
#include "task_a/TaskAController.h"
#include "task_b/TaskBController.h"

using namespace seg;

static int failures = 0;
#define CHECK(cond, msg)                                               \
    do {                                                               \
        if (!(cond)) { std::printf("  FAIL: %s\n", msg); ++failures; }  \
        else std::printf("  ok:   %s\n", msg);                         \
    } while (0)

static uint8_t clamp8(double v) { return uint8_t(v < 0 ? 0 : v > 255 ? 255 : std::lround(v)); }

// gray image: 3 vertical bands (50 / 130 / 210) + gaussian noise
static Image makeGray3(int w, int h, double sigma) {
    std::mt19937 rng(1);
    std::normal_distribution<double> noise(0.0, sigma);
    Image img(w, h, 1);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const double base = x < w / 3 ? 50 : x < 2 * w / 3 ? 130 : 210;
            img.at(x, y) = clamp8(base + noise(rng));
        }
    return img;
}

// colour image: 4 quadrants with distinct colours + noise
static Image makeColor4(int w, int h, double sigma) {
    std::mt19937 rng(2);
    std::normal_distribution<double> noise(0.0, sigma);
    const int col[4][3] = {{200, 40, 40}, {40, 200, 40}, {40, 40, 200}, {220, 220, 60}};
    Image img(w, h, 3);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const int q = (y < h / 2 ? 0 : 2) + (x < w / 2 ? 0 : 1);
            for (int c = 0; c < 3; ++c) img.at(x, y, c) = clamp8(col[q][c] + noise(rng));
        }
    return img;
}

// fraction of pixels whose label equals the majority label of their true quadrant
static double quadrantPurity(const LabelMap& lm, int k) {
    const int w = lm.width, h = lm.height;
    long long good = 0;
    for (int q = 0; q < 4; ++q) {
        std::vector<long long> cnt(size_t(k) + 1, 0);
        const int x0 = (q % 2) * (w / 2), x1 = x0 + w / 2, y0 = (q / 2) * (h / 2), y1 = y0 + h / 2;
        for (int y = y0; y < y1; ++y)
            for (int x = x0; x < x1; ++x) ++cnt[size_t(lm.at(x, y))];
        good += *std::max_element(cnt.begin(), cnt.end());
    }
    return double(good) / double(w * h);
}

int main() {
    std::printf("== Task A ==\n");
    const Image g = makeGray3(240, 120, 8.0);
    const auto hist = computeHistogram(g);

    const int otsu = OtsuThreshold::compute(hist);
    std::printf("Otsu = %d\n", otsu);
    CHECK(otsu > 50 && otsu < 210, "Otsu threshold lies between the outer modes");

    const int itm = OptimalThreshold::iterativeMean(hist);
    const int gmm = OptimalThreshold::gaussianMixture(hist);
    std::printf("iterative = %d, gaussian-mixture = %d\n", itm, gmm);
    CHECK(itm > 50 && itm < 210, "iterative-mean threshold sane");
    CHECK(gmm > 50 && gmm < 210, "Gaussian-mixture threshold sane");

    const auto th3 = SpectralThreshold::compute(hist, 3);
    std::printf("spectral(3) = %d, %d\n", th3[0], th3[1]);
    CHECK(th3.size() == 2 && th3[0] > 50 && th3[0] < 130 && th3[1] > 130 && th3[1] < 210,
          "3-class spectral thresholds separate the three bands");
    const auto th2 = SpectralThreshold::compute(hist, 2);
    CHECK(th2.size() == 1 && std::abs(th2[0] - otsu) <= 2, "2-class spectral == Otsu");
    const auto th4 = SpectralThreshold::compute(hist, 4);
    CHECK(th4.size() == 3 && th4[0] < th4[1] && th4[1] < th4[2], "4-class spectral thresholds ascending");

    // local threshold on an unevenly lit image: Sauvola should still find the dark text blobs
    Image lit(200, 100, 1);
    for (int y = 0; y < 100; ++y)
        for (int x = 0; x < 200; ++x) lit.at(x, y) = clamp8(60 + x * 0.9);  // illumination ramp
    for (int y = 40; y < 60; ++y)
        for (int x = 20; x < 180; x += 40)
            for (int xx = x; xx < x + 10; ++xx) lit.at(xx, y) = clamp8(lit.at(xx, y) - 50);
    LocalThreshold::Params lp;
    lp.method = LocalThreshold::Method::Mean;
    lp.window = 25;
    lp.C = 10;
    const auto lr = LocalThreshold(lp).run(lit);
    int blobsDark = 0, blobsTotal = 0;
    for (int x = 20; x < 180; x += 40) {
        ++blobsTotal;
        if (lr.labels.at(x + 5, 50) == 0) ++blobsDark;
    }
    CHECK(blobsDark == blobsTotal, "local (mean) threshold picks out dark blobs despite illumination ramp");
    const auto globalRes = OtsuThreshold().run(lit);
    int globalDark = 0;
    for (int x = 20; x < 180; x += 40)
        if (globalRes.labels.at(x + 5, 50) == 0) ++globalDark;
    std::printf("(global Otsu finds %d/%d blobs on the same image)\n", globalDark, blobsTotal);

    CHECK(TaskAController::runAll(g).size() == 4, "TaskAController returns 4 results");

    std::printf("== Task B ==\n");
    const Image c = makeColor4(160, 120, 10.0);

    TaskBParams p;
    p.kmeansK = 4;
    p.aggloClusters = 4;
    p.meanShiftHs = 6;
    p.meanShiftHr = 30;
    p.growTolerance = 40;
    const auto rs = TaskBController::runAll(c, p);
    for (const auto& r : rs) {
        const double pur = quadrantPurity(r.result.labels, std::max(1, r.result.labels.numLabels));
        std::printf("%-16s regions=%-4d purity=%.3f  %.0f ms  [%s]\n", r.tag.c_str(), r.result.labels.numLabels, pur,
                    r.result.elapsedMs, r.result.info.c_str());
        CHECK(r.result.visual.width == c.width && r.result.visual.channels == 3, (r.tag + ": visual size ok").c_str());
        CHECK(pur > 0.97, (r.tag + ": quadrants recovered (purity > 0.97)").c_str());
    }
    CHECK(rs[0].result.labels.numLabels == 4, "k-means: 4 labels");
    CHECK(rs[2].result.labels.numLabels == 4, "agglomerative: exactly 4 clusters");
    CHECK(rs[1].result.labels.numLabels >= 4 && rs[1].result.labels.numLabels <= 8, "region growing: about 4 regions");
    CHECK(rs[3].result.labels.numLabels >= 4 && rs[3].result.labels.numLabels <= 8, "mean shift: about 4 regions");

    // gray input through task B
    const auto rg = TaskBController::runAll(g, p);
    for (const auto& r : rg) {
        std::printf("gray %-16s regions=%d\n", r.tag.c_str(), r.result.labels.numLabels);
        CHECK(r.result.visual.channels == 1, (r.tag + ": gray in -> gray out").c_str());
    }

    // PNM round trip
    Image back;
    CHECK(savePNM(c, "roundtrip.ppm") && loadPNM("roundtrip.ppm", back) && back.data == c.data, "PPM round trip");
    std::remove("roundtrip.ppm");

    std::printf("\n%s (%d failure%s)\n", failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED", failures,
                failures == 1 ? "" : "s");
    return failures ? 1 : 0;
}
