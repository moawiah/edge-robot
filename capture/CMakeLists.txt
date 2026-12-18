cmake_minimum_required(VERSION 3.22)
project(capture LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenCV REQUIRED COMPONENTS core videoio)

add_executable(capture src/main.cpp)
target_link_libraries(capture PRIVATE ${OpenCV_LIBS})
target_compile_options(capture PRIVATE -Wall -Wextra -Wpedantic)