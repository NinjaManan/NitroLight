cmake_minimum_required(VERSION 3.20)

project(NitroLight.Core LANGUAGES CXX)

# Sources
set(CORE_SOURCES
    NitroLight.Core.hpp
    ColorConversion.cpp
    ConfigurationManager.cpp
)

# Headers
set(CORE_HEADERS
    NitroLight.Core.hpp
)

# Create static library
add_library(NitroLight.Core STATIC ${CORE_SOURCES} ${CORE_HEADERS})

# Target properties
target_include_directories(NitroLight.Core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(NitroLight.Core
    PRIVATE
        NITROLIGHT_CORE_EXPORTS
        WIN32
        _WINDOWS
        _CRT_SECURE_NO_WARNINGS
        NOMINMAX
)

target_compile_options(NitroLight.Core
    PRIVATE
        /MP
        /permissive-
        /Zc:__cplusplus
        /Zc:throwingNew
        /W4
        /wd4201  # nonstandard extension used: nameless struct/union
)

# Link libraries
target_link_libraries(NitroLight.Core
    PUBLIC
        ${D3D11_LIB}
        ${DXGI_LIB}
)

# Install
install(TARGETS NitroLight.Core
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION bin
    RUNTIME DESTINATION bin
)

install(FILES ${CORE_HEADERS} DESTINATION include/NitroLight/Core)