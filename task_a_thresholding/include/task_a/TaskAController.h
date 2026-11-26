#pragma once
#include <vector>

#include "common/SegmenterBase.h"

namespace seg {

// Task A entry point: runs every thresholding method of part (a) on one image.
struct TaskAParams {
    int spectralClasses = 3;   // number of modes for the spectral method
    int localWindow = 31;
    double localK = 0.2;
};

class TaskAController {
public:
    // Optimal, Otsu, Spectral and Local (Sauvola), in this order.
    static std::vector<NamedResult> runAll(const Image& input, const TaskAParams& params = TaskAParams());
};

}  // namespace seg
