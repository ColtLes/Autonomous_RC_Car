cmake_minimum_required(VERSION 3.10)

# Define the project name
# C is required because the VL53L1X driver is written in C
project(Pi5App VERSION 1.0 LANGUAGES C CXX)

# Require C++17 or higher
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED)
find_package(GTest REQUIRED)

enable_testing()


# # ============================================================
# VL53L1X Driver
# ============================================================
set(VL53L1X_ROOT
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/STSW-IMG009_v3.5.5
)

set(VL53L1X_CORE_DIR
    ${VL53L1X_ROOT}/API/core
)

set(VL53L1X_PLATFORM_DIR
    ${VL53L1X_ROOT}/API/platform
)

add_library(VL53L1XDriver
    ${VL53L1X_CORE_DIR}/VL53L1X_api.c
    ${VL53L1X_CORE_DIR}/VL53L1X_calibration.c
)

target_include_directories(VL53L1XDriver PUBLIC
    ${VL53L1X_CORE_DIR}
    ${VL53L1X_PLATFORM_DIR}
)

# ============================================================
# Pi5 Application
# ============================================================

add_executable(Pi5App
    main.cpp
    config.hpp
)

target_include_directories(Pi5App PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)


# ============================================================
# Project Libraries
# ============================================================

add_subdirectory(utils)
add_subdirectory(controller)
add_subdirectory(gpio)
add_subdirectory(tof_sensor)
add_subdirectory(navigation)


# ============================================================
# Application Dependencies
# ============================================================

target_link_libraries(Pi5App PRIVATE
    controller
    gpio
    ToFSensors
    navigation
)