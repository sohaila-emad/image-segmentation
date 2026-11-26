#pragma once
#include <string>
#include <vector>

#include "common/Image.h"

namespace seg {

struct SegmentationResult {
    Image visual;                 // what the GUI shows / what gets saved
    LabelMap labels;              // per-pixel labels (0/1 for binary methods)
    std::vector<int> thresholds;  // global threshold methods only
    double elapsedMs = 0.0;
    std::string info;             // short human-readable summary
};

// A result plus a name, used by the "run everything" controllers and batch export.
struct NamedResult {
    std::string tag;    // file-name friendly, e.g. "otsu"
    std::string title;  // display name, e.g. "Otsu"
    SegmentationResult result;
};

// Common interface of every method in task A and task B.
class SegmenterBase {
public:
    virtual ~SegmenterBase() = default;
    virtual std::string name() const = 0;
    virtual SegmentationResult run(const Image& input) const = 0;
};

}  // namespace seg
