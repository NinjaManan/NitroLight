cmake_minimum_required(VERSION 3.20)
project(NitroLight.NativeTest LANGUAGES CXX)

# Include core CMake config
include(${CMAKE_SOURCE_DIR}/CMakeLists.txt)

# Create test executable
add_executable(NitroLight.NativeTest NativeTest.cpp)

# Link against our static libraries
target_link_libraries(NitroLight.NativeTest
    PRIVATE
        NitroLight.Core
        NitroLight.Capture
        NitroLight.Color
        NitroLight.Keyboard
        ${D3D11_LIB}
        ${DXGI_LIB}
        ${D3DCOMPILER_LIB}
        ${KERNEL32_LIB}
        ${USER32_LIB}
        ${GDI32_LIB}
        ${OLE32_LIB}
        ${OLEAUT32_LIB}
        ${ADVAPI32_LIB}
        ${SHELL32_LIB}
        ${WINSPOOL_LIB}
        ${COMDLG32_LIB}
        ${UUID_LIB}
)
