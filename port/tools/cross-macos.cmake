# The port for macOS (Apple silicon, arm64) by zig cc, from Linux: a check
# of the macOS build without a Mac (docs/PORT.md, "Packages").  zig carries
# macOS's libc headers and libSystem's stubs, so the headless executable
# links; it can't run here.  No SDL or OpenGL (they need Apple's
# frameworks): CI's macos job builds the app on a Mac.
# -DPORT_ZIG_TARGET=x86_64-macos.11.0 for an Intel Mac's.
#   cmake -S port -B build/port-macos -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/port/tools/cross-macos.cmake
#   cmake --build build/port-macos
# zig is $ZIG or the PATH's.  From MechaJudgeLA's cross-macos.cmake and
# cross-zig.cmake, after Fuse64's (the same author: NOTICES.md).
if(NOT PORT_ZIG_TARGET)
    set(PORT_ZIG_TARGET aarch64-macos.11.0)
endif()
if(PORT_ZIG_TARGET MATCHES "^x86_64")
    set(CMAKE_SYSTEM_PROCESSOR x86_64)
else()
    set(CMAKE_SYSTEM_PROCESSOR arm64)
endif()
set(CMAKE_SYSTEM_NAME Darwin)
if(NOT PORT_ZIG)
    if(DEFINED ENV{ZIG})
        set(PORT_ZIG $ENV{ZIG})
    else()
        find_program(PORT_ZIG zig NO_CACHE)
    endif()
    if(NOT PORT_ZIG)
        message(FATAL_ERROR "no zig: set ZIG=/path/to/zig, or put ziglang.org's in the PATH")
    endif()
    set(PORT_ZIG ${PORT_ZIG} CACHE FILEPATH "zig, whose cc cross-compiles the port")
endif()
# (program_vars.py runs one word, and `zig cc` is two: the host's clang)
find_program(PORT_AST_CLANG_FOUND clang NO_CACHE)
set(PORT_AST_CLANG ${PORT_AST_CLANG_FOUND} CACHE FILEPATH "the clang program_vars.py reads the C with")
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES PORT_ZIG PORT_ZIG_TARGET)
set(CMAKE_C_COMPILER ${PORT_ZIG} cc)
# (zig cc turns UBSan's traps on where no -O is given)
set(CMAKE_C_FLAGS_INIT -fno-sanitize=undefined)
set(CMAKE_C_COMPILER_TARGET ${PORT_ZIG_TARGET})
set(PORT_SDL OFF CACHE BOOL "a window and input (SDL2)")
# (zig is the SDK: no -isysroot, no -arch, no xcrun)
set(CMAKE_OSX_SYSROOT "" CACHE PATH "")
set(CMAKE_OSX_ARCHITECTURES "" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "" CACHE STRING "")
# (the archives LLVM's: binutils' ranlib garbles Mach-O objects' index)
find_program(PORT_LLVM_AR NAMES llvm-ar llvm-ar-21 llvm-ar-20 llvm-ar-18 REQUIRED)
find_program(PORT_LLVM_RANLIB NAMES llvm-ranlib llvm-ranlib-21 llvm-ranlib-20 llvm-ranlib-18 REQUIRED)
set(CMAKE_AR ${PORT_LLVM_AR} CACHE FILEPATH "")
set(CMAKE_RANLIB ${PORT_LLVM_RANLIB} CACHE FILEPATH "")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH ${CMAKE_CURRENT_LIST_DIR}/no-target-root)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
