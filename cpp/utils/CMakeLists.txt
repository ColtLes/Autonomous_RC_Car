# Files for utils library
add_library(utils INTERFACE
    logger.hpp
)
set_target_properties(utils PROPERTIES LINKER_LANGUAGE CXX)

# Include directories for the utils library
target_include_directories(utils INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

# Add tests for the utils library
add_executable(UtilsTests
    tests.cpp
)

# Link the utils library and GTest to the test executable
target_link_libraries(UtilsTests PRIVATE
    utils
    GTest::gtest_main
)

# Enable testing for the utils library
add_test(
    NAME UtilsTests
    COMMAND UtilsTests
)