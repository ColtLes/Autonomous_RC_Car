# Files for camera library
add_library(camera
    camera.cpp
    camera.hpp
)

# Include directories for the camera library
target_include_directories(camera PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

# Link OpenCV libraries to the camera library
target_link_libraries(camera PUBLIC
    utils
    ${OpenCV_LIBS}
)

# Add tests for the camera library
add_executable(CameraTests
    tests.cpp
)

# Link the camera library and GTest to the test executable
target_link_libraries(CameraTests PUBLIC
    utils    
    camera
    GTest::gtest_main
)

# Enable testing for the camera library
add_test(
    NAME CameraTests
    COMMAND CameraTests
)