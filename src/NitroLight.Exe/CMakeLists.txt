cmake_minimum_required(VERSION 3.20)
project(NitroLightExe LANGUAGES CXX)

add_executable(NitroLightExe NitroLightExe.cpp)

target_include_directories(NitroLightExe
    PRIVATE
        ${CMAKE_SOURCE_DIR}/src/NitroLight.Core
        ${CMAKE_SOURCE_DIR}/src/NitroLight.Capture
        ${CMAKE_SOURCE_DIR}/src/NitroLight.Color
        ${CMAKE_SOURCE_DIR}/src/NitroLight.Keyboard
)

target_link_libraries(NitroLightExe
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
