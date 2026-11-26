#pragma once
#include "common/SegmenterBase.h"

namespace seg {

// Unsupervised region growing.
//  1. Pixels are ranked by local gradient, so seeds are taken from flat areas first.
//  2. The first unlabelled pixel in that order becomes a seed; its region grows
//     (4-connectivity, breadth first) by adding neighbours whose colour is within
//     `tolerance` (Euclidean distance) of the region's running mean.
//  3. Regions smaller than minRegion pixels are merged into their most similar neighbour.
class RegionGrowing : public SegmenterBase {
public:
    struct Params {
        double tolerance = 20.0;
        int minRegion = 50;
        int preBlurRadius = 1;  // light smoothing so noise does not stop the growth
    };

    RegionGrowing() : p_() {}
    explicit RegionGrowing(const Params& p) : p_(p) {}

    std::string name() const override { return "Region growing"; }
    SegmentationResult run(const Image& input) const override;

private:
    Params p_;
};

}  // namespace seg
