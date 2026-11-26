#include "TaskBPanel.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "task_b/AgglomerativeSegmenter.h"
#include "task_b/KMeansSegmenter.h"
#include "task_b/MeanShiftSegmenter.h"
#include "task_b/RegionGrowing.h"

namespace {
enum Method { KMeans, Growing, Agglomerative, MeanShift };

const char* kDescriptions[] = {
    "Sorts the pixels into k colour groups. Fast, and a good first thing to try.",
    "Starts in calm areas and spreads outwards while neighbouring pixels look similar.",
    "Starts with tiny pieces and keeps joining the most similar neighbours until the number of regions you chose is left.",
    "Lets every pixel slide towards the nearest cluster of similar colours. Finds the number of regions by itself, but can be slow.",
};
}  // namespace

TaskBPanel::TaskBPanel(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(10);

    method_ = new QComboBox;
    method_->addItems({"K-means", "Region growing", "Agglomerative (Ward)", "Mean shift"});

    desc_ = new QLabel;
    desc_->setObjectName("desc");
    desc_->setWordWrap(true);

    k_ = new QSpinBox;
    k_->setRange(2, 32);
    k_->setValue(4);
    k_->setToolTip("How many colour groups to make.");

    spatial_ = new QDoubleSpinBox;
    spatial_->setRange(0.0, 3.0);
    spatial_->setSingleStep(0.1);
    spatial_->setDecimals(1);
    spatial_->setValue(0.0);
    spatial_->setToolTip("0 = colour only. Higher values also use the pixel position, giving smoother regions.");

    tolerance_ = new QDoubleSpinBox;
    tolerance_->setRange(1.0, 150.0);
    tolerance_->setValue(20.0);
    tolerance_->setToolTip("How different a pixel's colour may be from the region average and still join it.");

    minRegion_ = new QSpinBox;
    minRegion_->setRange(1, 20000);
    minRegion_->setValue(50);
    minRegion_->setToolTip("Regions smaller than this many pixels are merged into their closest neighbour.");

    clusters_ = new QSpinBox;
    clusters_->setRange(2, 64);
    clusters_->setValue(6);
    clusters_->setToolTip("How many regions should be left at the end.");

    hs_ = new QSpinBox;
    hs_->setRange(2, 30);
    hs_->setValue(8);
    hs_->setToolTip("How far (in pixels) a pixel looks around. Bigger = slower.");

    hr_ = new QDoubleSpinBox;
    hr_->setRange(2.0, 120.0);
    hr_->setValue(16.0);
    hr_->setToolTip("How similar colours must be to count as the same. Bigger = fewer regions.");

    auto* methodBox = new QGroupBox("1. Choose a method");
    auto* methodLayout = new QVBoxLayout(methodBox);
    methodLayout->addWidget(method_);
    methodLayout->addWidget(desc_);

    auto* settingsBox = new QGroupBox("2. Adjust the settings");
    auto* form = new QFormLayout(settingsBox);
    form->addRow("Colour groups (k)", k_);
    form->addRow("Position weight", spatial_);
    form->addRow("Colour tolerance", tolerance_);
    form->addRow("Smallest region", minRegion_);
    form->addRow("Final regions", clusters_);
    form->addRow("Look-around (hs)", hs_);
    form->addRow("Colour range (hr)", hr_);

    auto* run = new QPushButton("Run this method");
    auto* runAll = new QPushButton("Compare all methods");
    runAll->setObjectName("secondary");
    runAll->setToolTip("Runs every segmentation method and shows them side by side");

    layout->addWidget(methodBox);
    layout->addWidget(settingsBox);
    layout->addWidget(run);
    layout->addWidget(runAll);
    layout->addStretch(1);

    connect(run, &QPushButton::clicked, this, &TaskBPanel::runRequested);
    connect(runAll, &QPushButton::clicked, this, &TaskBPanel::runAllRequested);
    connect(method_, &QComboBox::currentIndexChanged, this, [this]() { updateEnabled(); });
    updateEnabled();
}

void TaskBPanel::updateEnabled() {
    const int m = method_->currentIndex();
    desc_->setText(kDescriptions[m]);
    k_->setEnabled(m == KMeans);
    spatial_->setEnabled(m == KMeans);
    tolerance_->setEnabled(m == Growing);
    minRegion_->setEnabled(m == Growing || m == MeanShift);
    clusters_->setEnabled(m == Agglomerative);
    hs_->setEnabled(m == MeanShift);
    hr_->setEnabled(m == MeanShift);
}

seg::TaskBParams TaskBPanel::params() const {
    seg::TaskBParams p;
    p.kmeansK = k_->value();
    p.kmeansSpatial = spatial_->value();
    p.growTolerance = tolerance_->value();
    p.minRegion = minRegion_->value();
    p.aggloClusters = clusters_->value();
    p.meanShiftHs = hs_->value();
    p.meanShiftHr = hr_->value();
    return p;
}

gui::Job TaskBPanel::allJob() const {
    const seg::TaskBParams p = params();
    return [p](const seg::Image& img) { return seg::TaskBController::runAll(img, p); };
}

gui::Job TaskBPanel::selectedJob() const {
    const int m = method_->currentIndex();
    const seg::TaskBParams p = params();

    return [m, p](const seg::Image& img) {
        std::vector<seg::NamedResult> out;
        auto add = [&](const char* tag, const seg::SegmenterBase& s) { out.push_back({tag, s.name(), s.run(img)}); };
        switch (m) {
            case KMeans: {
                seg::KMeansSegmenter::Params q;
                q.k = p.kmeansK;
                q.spatialWeight = p.kmeansSpatial;
                add("kmeans", seg::KMeansSegmenter(q));
                break;
            }
            case Growing: {
                seg::RegionGrowing::Params q;
                q.tolerance = p.growTolerance;
                q.minRegion = p.minRegion;
                add("region_growing", seg::RegionGrowing(q));
                break;
            }
            case Agglomerative: {
                seg::AgglomerativeSegmenter::Params q;
                q.numClusters = p.aggloClusters;
                add("agglomerative", seg::AgglomerativeSegmenter(q));
                break;
            }
            default: {
                seg::MeanShiftSegmenter::Params q;
                q.hs = p.meanShiftHs;
                q.hr = p.meanShiftHr;
                q.minRegion = p.minRegion;
                add("mean_shift", seg::MeanShiftSegmenter(q));
            }
        }
        return out;
    };
}
