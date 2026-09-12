cmake_minimum_required(VERSION 3.10)

# Define the project name
project(Pi5App VERSION 1.0 LANGUAGES CXX)

# Require C++17 or higher
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED)
find_package(GTest REQUIRED)

enable_testing()

# Point to your source file and name your output executable
add_executable(Pi5App main.cpp)

add_subdirectory(utils)
add_subdirectory(camera)
