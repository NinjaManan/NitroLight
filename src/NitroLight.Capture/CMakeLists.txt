cmake_minimum_required(VERSION 3.20)

project(NitroLight.Capture LANGUAGES CXX)

# Sources
set(CAPTURE_SOURCES
    CaptureHelpers.cpp
    DesktopDuplication.cpp
    GraphicsCapture.cpp
)

# Headers
set(CAPTURE_HEADERS
    ScreenCapture.hpp
)

# Create shared library (DLL)
add_library(NitroLight.Capture STATIC ${CAPTURE_SOURCES} ${CAPTURE_HEADERS})

# Target properties
target_include_directories(NitroLight.Capture
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(NitroLight.Capture
    PRIVATE
        NITROLIGHT_CAPTURE_EXPORTS
        WIN32
        _WINDOWS
        _CRT_SECURE_NO_WARNINGS
        NOMINMAX
)

target_compile_options(NitroLight.Capture
    PRIVATE
        /MP
        /permissive-
        /Zc:__cplusplus
        /Zc:throwingNew
        /W4
        /wd4201
)

# Link libraries - let CMake find standard Windows libs automatically
target_link_libraries(NitroLight.Capture
    PUBLIC
        NitroLight.Core
        ${D3D11_LIB}
        ${DXGI_LIB}
        ${D3DCOMPILER_LIB}
)

# Install
install(TARGETS NitroLight.Capture
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION bin
    RUNTIME DESTINATION bin
)

install(FILES ${CAPTURE_HEADERS} DESTINATION include/NitroLight/Capture)
