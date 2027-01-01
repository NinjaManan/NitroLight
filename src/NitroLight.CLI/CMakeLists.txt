cmake_minimum_required(VERSION 3.20)
project(NitroLightCLI LANGUAGES CXX)

add_executable(NitroLightCLI NitroLightCLI.cpp)

target_include_directories(NitroLightCLI
    PRIVATE
        ${CMAKE_SOURCE_DIR}/src/NitroLight.Core
        ${CMAKE_SOURCE_DIR}/src/NitroLight.Capture
        ${CMAKE_SOURCE_DIR}/src/NitroLight.Color
        ${CMAKE_SOURCE_DIR}/src/NitroLight.Keyboard
)

target_link_libraries(NitroLightCLI
    PRIVATE
        NitroLight.Core
        NitroLight.Capture
        NitroLight.Color
        NitroLight.Keyboard
        d3d11
        dxgi
        d3dcompiler
        kernel32
        user32
        gdi32
        ole32
        oleaut32
        advapi32
        shell32
        winspool
        comdlg32
        uuid
        windowsapp
        runtimeobject
)
