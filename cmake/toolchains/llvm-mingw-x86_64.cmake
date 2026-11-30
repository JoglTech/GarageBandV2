# Cross-compiles Thomis GaragenBand for 64-bit Windows from macOS or Linux using
# llvm-mingw (https://github.com/mstorsjo/llvm-mingw), the toolchain Qt uses for
# its "win64_llvm_mingw" packages.
#
#   cmake -S . -B build-win -G Ninja \
#     -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/llvm-mingw-x86_64.cmake \
#     -DLLVM_MINGW_ROOT=/path/to/llvm-mingw \
#     -DQT_HOST_PATH=/path/to/Qt/6.x.y/macos \
#     -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.y/llvm-mingw_64 \
#     -DFFMPEG_ROOT=/path/to/ffmpeg-win64-shared
#
# Qt for Windows and the host Qt (for moc/qmlcachegen/...) must have the same version.

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

if(NOT LLVM_MINGW_ROOT)
    set(LLVM_MINGW_ROOT "$ENV{LLVM_MINGW_ROOT}")
endif()
if(NOT LLVM_MINGW_ROOT)
    message(FATAL_ERROR "Set LLVM_MINGW_ROOT to the llvm-mingw installation directory.")
endif()
# Forward the setting to try_compile() projects.
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES LLVM_MINGW_ROOT)

set(_triple x86_64-w64-mingw32)
set(CMAKE_C_COMPILER   "${LLVM_MINGW_ROOT}/bin/${_triple}-clang")
set(CMAKE_CXX_COMPILER "${LLVM_MINGW_ROOT}/bin/${_triple}-clang++")
set(CMAKE_RC_COMPILER  "${LLVM_MINGW_ROOT}/bin/${_triple}-windres")

set(CMAKE_FIND_ROOT_PATH "${LLVM_MINGW_ROOT}/${_triple}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY BOTH)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE BOTH)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE BOTH)
