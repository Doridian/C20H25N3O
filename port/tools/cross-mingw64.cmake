# The port for 64-bit Windows, cross-compiled with MinGW-w64's GCC
# (x86_64-w64-mingw32-gcc; docs/PORT.md, "Packages"), as CI's windows job
# does.  LLP64: long is 4 bytes, pointers 8.
#   port/tools/ci/win64_libs.sh $PWD/build/win64-libs       (SDL2 and libepoxy, static)
#   cmake -S port -B build/win64-us -G Ninja -DPORT_VERSION=us -DPORT_TARGET_ROOT=$PWD/build/win64-libs \
#       -DCMAKE_TOOLCHAIN_FILE=$PWD/port/tools/cross-mingw64.cmake
#   cmake --build build/win64-us
# Without PORT_TARGET_ROOT a headless one (no SDL2 or OpenGL).  Where wine is
# in the PATH, ctest runs the tests in it.
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES PORT_TARGET_ROOT)
if(PORT_TARGET_ROOT)
    set(CMAKE_FIND_ROOT_PATH ${PORT_TARGET_ROOT})
    set(ENV{PKG_CONFIG_LIBDIR} ${PORT_TARGET_ROOT}/lib/pkgconfig)
else()
    set(PORT_SDL OFF CACHE BOOL "a window, sound and input (SDL2)")
endif()
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
# (none of the host's libraries)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
find_program(PORT_WINE wine NO_CMAKE_FIND_ROOT_PATH)
if(PORT_WINE)
    set(CMAKE_CROSSCOMPILING_EMULATOR ${PORT_WINE} CACHE STRING "what runs the target's programs here")
endif()
