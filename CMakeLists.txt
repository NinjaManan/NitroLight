cmake_minimum_required(VERSION 3.20)
project(NitroLight VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build shared libraries (DLLs)
set(BUILD_SHARED_LIBS ON)

# Platform settings
if(WIN32)
    set(CMAKE_SYSTEM_NAME Windows)
    set(CMAKE_SYSTEM_VERSION 10.0)
    add_compile_definitions(WIN32 _WINDOWS _CRT_SECURE_NO_WARNINGS NOMINMAX)
    add_compile_options(/MP /permissive- /Zc:__cplusplus /Zc:throwingNew)
endif()

# Build configurations
set(CMAKE_CONFIGURATION_TYPES "Debug;Release")
set(CMAKE_CXX_FLAGS_DEBUG "/MDd /Zi /Ob0 /Od /RTC1")
set(CMAKE_CXX_FLAGS_RELEASE "/MD /O2 /Ob2 /DNDEBUG")

# Output directories
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/src)

# Windows SDK paths - find Windows 10 SDK
set(WINDOWS_SDK_VERSION "10.0.26100.0")
find_path(WINDOWS_SDK_INCLUDE_DIR Windows.h
    PATHS "C:/Program Files (x86)/Windows Kits/10/Include/${WINDOWS_SDK_VERSION}"
    PATH_SUFFIXES um shared winrt cppwinrt
    NO_DEFAULT_PATH
)
find_path(WINDOWS_SDK_LIB_DIR kernel32.lib
    PATHS "C:/Program Files (x86)/Windows Kits/10/Lib/${WINDOWS_SDK_VERSION}"
    PATH_SUFFIXES um/x64
    NO_DEFAULT_PATH
)

if(WINDOWS_SDK_INCLUDE_DIR)
    message(STATUS "Found Windows SDK: ${WINDOWS_SDK_INCLUDE_DIR}")
    include_directories(${WINDOWS_SDK_INCLUDE_DIR})
else()
    message(WARNING "Windows SDK not found, using system paths")
endif()

if(WINDOWS_SDK_LIB_DIR)
    message(STATUS "Found Windows SDK libs: ${WINDOWS_SDK_LIB_DIR}")
    link_directories(${WINDOWS_SDK_LIB_DIR})
else()
    message(WARNING "Windows SDK libs not found")
endif()

# Find required Windows libraries
find_library(D3D11_LIB d3d11
    PATHS ${WINDOWS_SDK_LIB_DIR}
    NO_DEFAULT_PATH
)
find_library(DXGI_LIB dxgi
    PATHS ${WINDOWS_SDK_LIB_DIR}
    NO_DEFAULT_PATH
)
find_library(D3DCOMPILER_LIB d3dcompiler
    PATHS ${WINDOWS_SDK_LIB_DIR}
    NO_DEFAULT_PATH
)

# System libraries
find_library(KERNEL32_LIB kernel32)
find_library(USER32_LIB user32)
find_library(GDI32_LIB gdi32)
find_library(OLE32_LIB ole32)
find_library(OLEAUT32_LIB oleaut32)
find_library(UUID_LIB uuid)
find_library(ADVAPI32_LIB advapi32)
find_library(SHELL32_LIB shell32)
find_library(WINSPOOL_LIB winspool)
find_library(COMDLG32_LIB comdlg32)

# Add subdirectories for libraries
add_subdirectory(src/NitroLight.Core)
add_subdirectory(src/NitroLight.Capture)
add_subdirectory(src/NitroLight.Color)
add_subdirectory(src/NitroLight.Keyboard)

# Add CLI executable
add_subdirectory(src/NitroLight.CLI)

# Add Exe executable (validation test)
add_subdirectory(src/NitroLight.Exe)

# Enable testing (disabled for now - requires GTest)
# enable_testing()
# add_subdirectory(tests)

# Installation
install(TARGETS NitroLight.Core NitroLight.Capture NitroLight.Color NitroLight.Keyboard
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION bin
    RUNTIME DESTINATION bin
)

install(DIRECTORY ${CMAKE_SOURCE_DIR}/src/
    DESTINATION include
    FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp"
)

# CPack configuration for installer
set(CPACK_PACKAGE_NAME "NitroLight")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Real-time screen-to-keyboard RGB synchronization for Acer Nitro laptops")
set(CPACK_PACKAGE_VENDOR "NitroLight")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "NitroLight")
set(CPACK_GENERATOR "WIX")
set(CPACK_WIX_UPGRADE_GUID "YOUR-GUID-HERE")

include(CPack)
