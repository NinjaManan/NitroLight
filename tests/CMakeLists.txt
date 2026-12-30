cmake_minimum_required(VERSION 3.20)

project(NitroLight.Tests LANGUAGES CXX)

# Enable testing
enable_testing()

# Find GTest
find_package(GTest REQUIRED)

# Test sources
add_executable(ColorConversionTests
    ColorConversionTests.cpp
)

target_link_libraries(ColorConversionTests
    PRIVATE
        NitroLight.Core
        GTest::gtest
        GTest::gtest_main
)

add_test(NAME ColorConversionTests COMMAND ColorConversionTests)

add_executable(ColorExtractionTests
    ColorExtractionTests.cpp
)

target_link_libraries(ColorExtractionTests
    PRIVATE
        NitroLight.Core
        NitroLight.Color
        GTest::gtest
        GTest::gtest_main
)

add_test(NAME ColorExtractionTests COMMAND ColorExtractionTests)

add_executable(ConfigurationTests
    ConfigurationTests.cpp
)

target_link_libraries(ConfigurationTests
    PRIVATE
        NitroLight.Core
        GTest::gtest
        GTest::gtest_main
)

add_test(NAME ConfigurationTests COMMAND ConfigurationTests)

add_executable(KeyboardTests
    KeyboardTests.cpp
)

target_link_libraries(KeyboardTests
    PRIVATE
        NitroLight.Core
        NitroLight.Keyboard
        GTest::gtest
        GTest::gtest_main
)

add_test(NAME KeyboardTests COMMAND KeyboardTests)