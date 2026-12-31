cmake_minimum_required(VERSION 3.20)
project(NitroLightCLI LANGUAGES CXX)

# Link against our static libraries
add_executable(NitroLightCLI NitroLightCLI.cpp)

target_link_libraries(NitroLightCLI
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
