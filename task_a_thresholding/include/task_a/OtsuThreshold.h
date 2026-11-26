#pragma once
#include "common/SegmenterBase.h"

namespace seg {

// Otsu's method: the threshold that maximises the between-class variance.
class OtsuThreshold : public SegmenterBase {
public:
    std::string name() const override { return "Otsu"; }
    SegmentationResult run(const Image& input) const override;

    static int compute(const std::vector<double>& hist);
};

}  // namespace seg
