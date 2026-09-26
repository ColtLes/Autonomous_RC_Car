# ============================================================
# ToF Sensor Library
# ============================================================

add_library(ToFSensors
    vl53l1x.hpp
    vl53l1x.cpp
)

target_include_directories(ToFSensors PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(ToFSensors PUBLIC
    utils
    VL53L1XDriver
)


# ============================================================
# ToF Sensor Tests
# ============================================================

add_executable(ToFSensorTests
    tests.cpp
)

target_link_libraries(ToFSensorTests PUBLIC
    utils
    ToFSensors
    GTest::gtest_main
)

add_test(
    NAME ToFSensorTests
    COMMAND ToFSensorTests
)