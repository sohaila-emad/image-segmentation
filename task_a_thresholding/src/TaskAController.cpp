#include "task_a/TaskAController.h"

#include "task_a/LocalThreshold.h"
#include "task_a/OptimalThreshold.h"
#include "task_a/OtsuThreshold.h"
#include "task_a/SpectralThreshold.h"

namespace seg {

std::vector<NamedResult> TaskAController::runAll(const Image& input, const TaskAParams& p) {
    std::vector<NamedResult> out;

    OptimalThreshold optimal;
    out.push_back({"optimal", optimal.name(), optimal.run(input)});

    OtsuThreshold otsu;
    out.push_back({"otsu", otsu.name(), otsu.run(input)});

    SpectralThreshold spectral(p.spectralClasses);
    out.push_back({"spectral", spectral.name(), spectral.run(input)});

    LocalThreshold::Params lp;
    lp.method = LocalThreshold::Method::Sauvola;
    lp.window = p.localWindow;
    lp.k = p.localK;
    LocalThreshold local(lp);
    out.push_back({"local", local.name(), local.run(input)});

    return out;
}

}  // namespace seg
