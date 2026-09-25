# Files for controller library
add_library(controller
    xbox_controller.cpp
    xbox_controller.hpp
)

# Include directories for the controller library
target_include_directories(controller PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

# Link OpenCV libraries to the controller library
target_link_libraries(controller PUBLIC
    utils
)

# Add tests for the controller library
add_executable(XboxControllerTests
    tests.cpp
)

# Link the controller library and GTest to the test executable
target_link_libraries(XboxControllerTests PUBLIC
    utils    
    controller
    GTest::gtest_main
)

# Enable testing for the controller library
add_test(
    NAME XboxControllerTests
    COMMAND XboxControllerTests
)