#pragma once
#include <vector>

#include "common/Image.h"

namespace seg {

// 256-bin histogram of pixel counts (colour images are converted to gray first).
std::vector<double> computeHistogram(const Image& img);

// Counts -> probabilities (sum = 1). All-zero input stays all-zero.
std::vector<double> normalizeHistogram(const std::vector<double>& hist);

// Moving-average smoothing, applied `passes` times (more passes ~ Gaussian-like).
std::vector<double> smoothHistogram(const std::vector<double>& hist, int radius, int passes = 1);

// Indices of local maxima, highest first. Peaks closer than minDistance to an
// already accepted (higher) peak are dropped, as are peaks lower than
// minHeightFraction * (global max).
std::vector<int> findLocalMaxima(const std::vector<double>& hist, int minDistance,
                                 double minHeightFraction = 0.0);

}  // namespace seg
