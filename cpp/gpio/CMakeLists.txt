# Files for gpio library
add_library(gpio
    rc_pwm_output.hpp
    rc_pwm_output.cpp
)

# Include directories for the gpio library
target_include_directories(gpio PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

# Link OpenCV libraries to the gpio library
target_link_libraries(gpio PUBLIC
    utils
)

# Add tests for the gpio library
add_executable(GIPOTests
    tests.cpp
)

# Link the gpio library and GTest to the test executable
target_link_libraries(GIPOTests PUBLIC
    utils    
    gpio
    GTest::gtest_main
)

# Enable testing for the gpio library
add_test(
    NAME GIPOTests
    COMMAND GIPOTests
)