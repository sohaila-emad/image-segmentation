#pragma once
#include "common/SegmenterBase.h"

namespace seg {

// Optimal (Bayes) thresholding.
//  GaussianMixture : fits two Gaussians to the histogram with EM and puts the
//                    threshold where the two weighted densities cross
//                    (minimum-error threshold under the Gaussian assumption).
//  IterativeMean   : classic iterative scheme: T = (mean_below + mean_above) / 2
//                    repeated until T stops moving.
class OptimalThreshold : public SegmenterBase {
public:
    enum class Mode { GaussianMixture, IterativeMean };

    explicit OptimalThreshold(Mode mode = Mode::GaussianMixture) : mode_(mode) {}

    std::string name() const override;
    SegmentationResult run(const Image& input) const override;

    // Exposed so the tests (and the GUI) can reuse them on a raw histogram.
    static int iterativeMean(const std::vector<double>& hist);
    static int gaussianMixture(const std::vector<double>& hist);

private:
    Mode mode_;
};

}  // namespace seg
