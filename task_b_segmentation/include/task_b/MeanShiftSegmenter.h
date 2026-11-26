#pragma once
#include "common/SegmenterBase.h"

namespace seg {

// Mean shift segmentation (Comaniciu & Meer) in the joint spatial-range domain.
//  1. Every pixel (x, y, colour) climbs to a density mode: repeatedly replaced by the mean
//     of all pixels within spatial radius hs and colour distance hr (flat kernel).
//  2. Each pixel takes the colour of its mode (the "filtered" image).
//  3. Neighbouring pixels whose modes are closer than hr/2 are joined into one region
//     (union-find); tiny regions are merged into their most similar neighbour.
// Cost grows with hs^2, so keep hs modest (5..10) on large images.
class MeanShiftSegmenter : public SegmenterBase {
public:
    struct Params {
        int hs = 8;           // spatial bandwidth (pixels)
        double hr = 16.0;     // range (colour) bandwidth
        int maxIter = 10;
        int minRegion = 50;
    };

    MeanShiftSegmenter() : p_() {}
    explicit MeanShiftSegmenter(const Params& p) : p_(p) {}

    std::string name() const override { return "Mean shift"; }
    SegmentationResult run(const Image& input) const override;

private:
    Params p_;
};

}  // namespace seg
