# Files for navigation library
add_library(navigation
    navigation.hpp
    navigation.cpp
)

# Include directories for the navigation library
target_include_directories(navigation PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

# Link OpenCV libraries to the navigation library
target_link_libraries(navigation PUBLIC
    utils
)

# Add tests for the navigation library
add_executable(NavigationTests
    tests.cpp
)

# Link the navigation library and GTest to the test executable
target_link_libraries(NavigationTests PUBLIC
    utils    
    navigation
    GTest::gtest_main
)

# Enable testing for the navigation library
add_test(
    NAME NavigationTests
    COMMAND NavigationTests
)