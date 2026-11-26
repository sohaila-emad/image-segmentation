#pragma once
#include "common/SegmenterBase.h"

namespace seg {

// "Spectral" / multi-level thresholding for histograms with more than two modes.
// Finds the (numClasses - 1) thresholds that maximise the total between-class
// variance (multi-level Otsu). The search is exact: dynamic programming over the
// 256-bin histogram, O(numClasses * 256^2).
class SpectralThreshold : public SegmenterBase {
public:
    explicit SpectralThreshold(int numClasses = 3) : classes_(numClasses < 2 ? 2 : numClasses) {}

    std::string name() const override { return "Spectral (multi-level, " + std::to_string(classes_) + " classes)"; }
    SegmentationResult run(const Image& input) const override;

    // Returns ascending thresholds t_1 < ... < t_{K-1}; class j = (t_j, t_{j+1}].
    static std::vector<int> compute(const std::vector<double>& hist, int numClasses);

private:
    int classes_;
};

}  // namespace seg
