#pragma once
#include <cstdint>

#include "common/SegmenterBase.h"

namespace seg {

// K-means clustering of pixels (from scratch): k-means++ seeding + Lloyd iterations.
// Features are the pixel intensity (gray) or RGB (colour). With spatialWeight > 0 the
// pixel position is appended as two extra features, which gives smoother regions.
class KMeansSegmenter : public SegmenterBase {
public:
    struct Params {
        int k = 4;
        int maxIter = 50;
        double spatialWeight = 0.0;  // 0 = colour only, ~0.3..1 = mix in position
        uint32_t seed = 12345;
    };

    KMeansSegmenter() : p_() {}
    explicit KMeansSegmenter(const Params& p) : p_(p) {}

    std::string name() const override { return "K-means (k=" + std::to_string(p_.k) + ")"; }
    SegmentationResult run(const Image& input) const override;

private:
    Params p_;
};

}  // namespace seg
