add_library(task_b STATIC
    src/KMeansSegmenter.cpp
    src/RegionGrowing.cpp
    src/AgglomerativeSegmenter.cpp
    src/MeanShiftSegmenter.cpp
    src/TaskBController.cpp
)
target_include_directories(task_b PUBLIC include)
target_link_libraries(task_b PUBLIC common)
