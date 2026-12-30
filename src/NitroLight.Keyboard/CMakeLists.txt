cmake_minimum_required(VERSION 3.20)

project(NitroLight.Keyboard LANGUAGES CXX)

# Sources
set(KEYBOARD_SOURCES
    KeyboardInterface.hpp
    AcerECBackend.cpp
    KeyboardManager.cpp
)

# Headers
set(KEYBOARD_HEADERS
    KeyboardInterface.hpp
)

# Create static library
add_library(NitroLight.Keyboard STATIC ${KEYBOARD_SOURCES} ${KEYBOARD_HEADERS})

# Target properties
target_include_directories(NitroLight.Keyboard
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/src/NitroLight.Core
)

target_compile_definitions(NitroLight.Keyboard
    PRIVATE
        NITROLIGHT_KEYBOARD_EXPORTS
        WIN32
        _WINDOWS
        _CRT_SECURE_NO_WARNINGS
        NOMINMAX
)

target_compile_options(NitroLight.Keyboard
    PRIVATE
        /MP
        /permissive-
        /Zc:__cplusplus
        /Zc:throwingNew
        /W4
        /wd4201
)

# Link libraries
target_link_libraries(NitroLight.Keyboard
    PUBLIC
        NitroLight.Core
)

# Install
install(TARGETS NitroLight.Keyboard
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION bin
    RUNTIME DESTINATION bin
)

install(FILES ${KEYBOARD_HEADERS} DESTINATION include/NitroLight/Keyboard)