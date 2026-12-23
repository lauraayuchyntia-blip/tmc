cmake_minimum_required(VERSION 3.18.1)
project(picori_launcher LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(picori_launcher SHARED
    launcher_config.cpp
    gba_rom_info.cpp
    gl_renderer.cpp
    launcher_ui.cpp
    jni_bridge.cpp
)

target_compile_options(picori_launcher PRIVATE -O2 -Wall -Wextra)

find_library(log-lib log)
find_library(gles3-lib GLESv3)
find_library(egl-lib EGL)

target_link_libraries(picori_launcher
    ${log-lib}
    ${gles3-lib}
    ${egl-lib}
)
