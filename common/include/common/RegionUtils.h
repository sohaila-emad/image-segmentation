#pragma once
#include "common/Image.h"

namespace seg {

// Splits every label into its 4-connected components and renumbers them 0..n-1
// (raster order). Returns n and updates lm.numLabels.
int relabelConnected(LabelMap& lm);

// Expects 4-connected regions numbered 0..n-1 (see relabelConnected). Every region
// smaller than minSize pixels is merged into the neighbouring region whose mean
// colour is closest. Labels are renumbered 0..m-1 afterwards.
void mergeSmallRegions(LabelMap& lm, const Image& img, int minSize);

}  // namespace seg
