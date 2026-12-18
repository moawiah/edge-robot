cmake_minimum_required(VERSION 3.22)
project(capture LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenCV REQUIRED COMPONENTS core videoio)

# Library: the code that needs no camera (statistics, later the queue)
add_library(capture_core src/frame_stats.cpp)
target_include_directories(capture_core PUBLIC include)
target_compile_options(capture_core PRIVATE -Wall -Wextra -Wpedantic)

# Program: the camera capture tool
add_executable(capture src/main.cpp)
target_link_libraries(capture PRIVATE capture_core ${OpenCV_LIBS})
target_compile_options(capture PRIVATE -Wall -Wextra -Wpedantic)

# Tests: GoogleTest is downloaded at configure time, pinned to one version
include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(capture_tests tests/test_frame_stats.cpp)
target_link_libraries(capture_tests PRIVATE capture_core GTest::gtest_main)
target_compile_options(capture_tests PRIVATE -Wall -Wextra -Wpedantic)

include(GoogleTest)
gtest_discover_tests(capture_tests)