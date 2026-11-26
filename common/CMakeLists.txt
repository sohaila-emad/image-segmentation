add_library(common STATIC
    src/ImageUtils.cpp
    src/Histogram.cpp
    src/RegionUtils.cpp
    src/ImageIO.cpp
)
target_include_directories(common PUBLIC include)

find_package(Threads REQUIRED)
target_link_libraries(common PUBLIC Threads::Threads)
