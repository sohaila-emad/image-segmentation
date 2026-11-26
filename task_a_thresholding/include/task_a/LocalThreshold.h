#pragma once
#include "common/SegmenterBase.h"

namespace seg {

// Local (adaptive) thresholding: every pixel gets its own threshold computed from
// the (window x window) neighbourhood around it. Integral images make the cost
// independent of the window size.
//   Mean    : T = mean - C
//   Niblack : T = mean + k * std
//   Sauvola : T = mean * (1 + k * (std / R - 1)),  R = 128
// Pixels brighter than T become foreground (white).
class LocalThreshold : public SegmenterBase {
public:
    enum class Method { Mean, Niblack, Sauvola };

    struct Params {
        Method method = Method::Sauvola;
        int window = 31;      // odd, in pixels
        double k = 0.2;       // Niblack / Sauvola sensitivity (Niblack usually -0.2)
        double C = 5.0;       // offset for the Mean method
    };

    LocalThreshold() : p_() {}
    explicit LocalThreshold(const Params& p) : p_(p) {}

    std::string name() const override;
    SegmentationResult run(const Image& input) const override;

private:
    Params p_;
};

}  // namespace seg
