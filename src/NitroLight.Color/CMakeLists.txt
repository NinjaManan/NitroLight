cmake_minimum_required(VERSION 3.20)

project(NitroLight.Color LANGUAGES CXX)

# Sources
set(COLOR_SOURCES
    ColorExtraction.hpp
    ColorExtraction.cpp
)

# Headers
set(COLOR_HEADERS
    ColorExtraction.hpp
)

# Create static library
add_library(NitroLight.Color STATIC ${COLOR_SOURCES} ${COLOR_HEADERS})

# Target properties
target_include_directories(NitroLight.Color
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/src/NitroLight.Core
)

target_compile_definitions(NitroLight.Color
    PRIVATE
        NITROLIGHT_COLOR_EXPORTS
        WIN32
        _WINDOWS
        _CRT_SECURE_NO_WARNINGS
        NOMINMAX
)

target_compile_options(NitroLight.Color
    PRIVATE
        /MP
        /permissive-
        /Zc:__cplusplus
        /Zc:throwingNew
        /W4
        /wd4201
)

# Link libraries
target_link_libraries(NitroLight.Color
    PUBLIC
        NitroLight.Core
)

# Install
install(TARGETS NitroLight.Color
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION bin
    RUNTIME DESTINATION bin
)

install(FILES ${COLOR_HEADERS} DESTINATION include/NitroLight/Color)