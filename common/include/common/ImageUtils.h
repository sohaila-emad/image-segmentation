#pragma once
#include <vector>

#include "common/Image.h"

namespace seg {

// RGB -> gray (ITU-R BT.601 luma). Gray input is returned unchanged.
Image toGray(const Image& src);

// Simple (2r+1)x(2r+1) mean filter, borders handled by averaging valid pixels only.
Image boxBlur(const Image& src, int radius);

// label = number of thresholds t with pixel > t  (so N thresholds -> N+1 classes).
LabelMap applyThresholds(const Image& gray, const std::vector<int>& thresholds);

// Visualisation helpers: label map -> displayable image.
Image labelsToGrayLevels(const LabelMap& labels);               // evenly spaced gray levels
Image labelsToPalette(const LabelMap& labels);                  // distinct colours
Image labelsToMeanColor(const Image& src, const LabelMap& lm);  // each region = its mean colour

}  // namespace seg
