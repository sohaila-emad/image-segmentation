#pragma once
#include <vector>

#include "common/SegmenterBase.h"

namespace seg {

// Task B entry point: runs every unsupervised segmentation method of part (b).
struct TaskBParams {
    int kmeansK = 4;
    double kmeansSpatial = 0.0;
    double growTolerance = 20.0;
    int minRegion = 50;
    int aggloClusters = 6;
    int meanShiftHs = 8;
    double meanShiftHr = 16.0;
};

class TaskBController {
public:
    // K-means, Region growing, Agglomerative and Mean shift, in this order.
    static std::vector<NamedResult> runAll(const Image& input, const TaskBParams& params = TaskBParams());
};

}  // namespace seg
