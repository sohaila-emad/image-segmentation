add_library(task_a STATIC
    src/OptimalThreshold.cpp
    src/OtsuThreshold.cpp
    src/SpectralThreshold.cpp
    src/LocalThreshold.cpp
    src/TaskAController.cpp
)
target_include_directories(task_a PUBLIC include)
target_link_libraries(task_a PUBLIC common)
