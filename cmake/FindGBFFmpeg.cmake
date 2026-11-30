# Finds the FFmpeg libraries needed for compressed audio export
# (libavformat, libavcodec, libavutil, libswresample).
#
# Search hints: FFMPEG_ROOT (CMake or environment variable), CMAKE_PREFIX_PATH,
# vcpkg toolchains, Homebrew, pkg-config.
#
# Result: GBFFmpeg_FOUND and the imported target GB::FFmpeg.
# (Named GBFFmpeg so it does not clash with the FindFFmpeg module shipped by Qt.)

set(_ffmpeg_hints
    ${FFMPEG_ROOT} $ENV{FFMPEG_ROOT}
    /opt/homebrew/opt/ffmpeg /usr/local/opt/ffmpeg /opt/homebrew /usr/local)

find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(PC_FFMPEG QUIET libavformat libavcodec libavutil libswresample)
endif()

find_path(FFmpeg_INCLUDE_DIR libavcodec/avcodec.h
    HINTS ${_ffmpeg_hints} ${PC_FFMPEG_INCLUDE_DIRS}
    PATH_SUFFIXES include)

set(_ffmpeg_libs)
foreach(_component avformat avcodec avutil swresample)
    find_library(FFmpeg_${_component}_LIBRARY NAMES ${_component}
        HINTS ${_ffmpeg_hints} ${PC_FFMPEG_LIBRARY_DIRS}
        PATH_SUFFIXES lib)
    list(APPEND _ffmpeg_libs FFmpeg_${_component}_LIBRARY)
endforeach()

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(GBFFmpeg REQUIRED_VARS FFmpeg_INCLUDE_DIR ${_ffmpeg_libs})

if(GBFFmpeg_FOUND AND NOT TARGET GB::FFmpeg)
    add_library(GB::FFmpeg INTERFACE IMPORTED)
    target_include_directories(GB::FFmpeg INTERFACE ${FFmpeg_INCLUDE_DIR})
    target_link_libraries(GB::FFmpeg INTERFACE
        ${FFmpeg_avformat_LIBRARY} ${FFmpeg_avcodec_LIBRARY}
        ${FFmpeg_swresample_LIBRARY} ${FFmpeg_avutil_LIBRARY})
endif()

mark_as_advanced(FFmpeg_INCLUDE_DIR FFmpeg_avformat_LIBRARY FFmpeg_avcodec_LIBRARY
                 FFmpeg_avutil_LIBRARY FFmpeg_swresample_LIBRARY)
