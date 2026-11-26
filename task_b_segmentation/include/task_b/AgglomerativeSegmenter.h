#pragma once
#include "common/SegmenterBase.h"

namespace seg {

// Agglomerative (bottom-up hierarchical) segmentation with Ward linkage.
//  - The image starts as a grid of small blocks (one region each). Using every pixel
//    as its own cluster would be far too slow, so the block size is chosen so there
//    are at most ~20000 initial regions (or set blockSize yourself).
//  - The two *adjacent* regions with the lowest Ward cost
//        n_a * n_b / (n_a + n_b) * ||mean_a - mean_b||^2
//    are merged repeatedly (priority queue, lazy invalidation) until numClusters remain.
//  - Finally, pixels on region borders are re-assigned to the closest neighbouring region
//    so edges are pixel accurate instead of block shaped.
class AgglomerativeSegmenter : public SegmenterBase {
public:
    struct Params {
        int numClusters = 6;
        int blockSize = 0;       // 0 = automatic
        int refineIterations = 3;
    };

    AgglomerativeSegmenter() : p_() {}
    explicit AgglomerativeSegmenter(const Params& p) : p_(p) {}

    std::string name() const override { return "Agglomerative (Ward, " + std::to_string(p_.numClusters) + " clusters)"; }
    SegmentationResult run(const Image& input) const override;

private:
    Params p_;
};

}  // namespace seg
