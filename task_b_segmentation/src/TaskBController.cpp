#include "task_b/TaskBController.h"

#include "task_b/AgglomerativeSegmenter.h"
#include "task_b/KMeansSegmenter.h"
#include "task_b/MeanShiftSegmenter.h"
#include "task_b/RegionGrowing.h"

namespace seg {

std::vector<NamedResult> TaskBController::runAll(const Image& input, const TaskBParams& p) {
    std::vector<NamedResult> out;

    KMeansSegmenter::Params kp;
    kp.k = p.kmeansK;
    kp.spatialWeight = p.kmeansSpatial;
    KMeansSegmenter km(kp);
    out.push_back({"kmeans", km.name(), km.run(input)});

    RegionGrowing::Params rp;
    rp.tolerance = p.growTolerance;
    rp.minRegion = p.minRegion;
    RegionGrowing rg(rp);
    out.push_back({"region_growing", rg.name(), rg.run(input)});

    AgglomerativeSegmenter::Params ap;
    ap.numClusters = p.aggloClusters;
    AgglomerativeSegmenter ag(ap);
    out.push_back({"agglomerative", ag.name(), ag.run(input)});

    MeanShiftSegmenter::Params mp;
    mp.hs = p.meanShiftHs;
    mp.hr = p.meanShiftHr;
    mp.minRegion = p.minRegion;
    MeanShiftSegmenter ms(mp);
    out.push_back({"mean_shift", ms.name(), ms.run(input)});

    return out;
}

}  // namespace seg
