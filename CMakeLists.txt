cmake_minimum_required(VERSION 3.21)
project(ImageSegmentationApp VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # lets VS Code IntelliSense find the include paths

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)   # the algorithms are slow in Debug
endif()

if(MSVC)
    add_compile_options(/W3 /utf-8 /permissive- /Zc:__cplusplus)
else()
    add_compile_options(-Wall -Wextra)
endif()

option(BUILD_GUI   "Build the Qt desktop application" ON)
option(BUILD_TESTS "Build the core sanity tests (no Qt needed)" ON)

add_subdirectory(common)                  # shared code
add_subdirectory(task_a_thresholding)     # part (a)
add_subdirectory(task_b_segmentation)     # part (b)

if(BUILD_GUI)
    add_subdirectory(gui)
endif()

if(BUILD_TESTS)
    add_executable(test_core tests/test_core.cpp)
    target_link_libraries(test_core PRIVATE task_a task_b)
    enable_testing()
    add_test(NAME core COMMAND test_core)
endif()
