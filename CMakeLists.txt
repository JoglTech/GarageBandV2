cmake_minimum_required(VERSION 3.21)

project(ThomisGaragenBand
    VERSION 1.0.0
    DESCRIPTION "A lightweight GarageBand-style digital audio workstation"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Multimedia Svg)

qt_standard_project_setup(REQUIRES 6.5)

option(GB_BUILD_TESTS "Build the Thomis GaragenBand unit tests" ON)
option(GB_ENABLE_FFMPEG "Use FFmpeg for MP3/AAC/FLAC/ALAC/Ogg/Opus export" ON)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
if(GB_ENABLE_FFMPEG)
    find_package(GBFFmpeg)
    if(NOT GBFFmpeg_FOUND)
        message(WARNING "FFmpeg not found: only WAV and AIFF export will be available. "
                        "Set FFMPEG_ROOT or install FFmpeg (see README).")
    endif()
endif()

include(cmake/CompilerWarnings.cmake)

add_subdirectory(src/core)
add_subdirectory(src/app)

if(GB_BUILD_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_subdirectory(tests)
endif()
