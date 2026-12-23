#!/usr/bin/env bash
# SDL2 and libepoxy for the Windows package: static libraries, built from
# their releases with MinGW-w64 into DIR, their licences in DIR/licenses
# (docs/PORT.md, "Packages").
#
#   port/tools/ci/win64_libs.sh DIR
#
# Needs x86_64-w64-mingw32-gcc, cmake, ninja, meson and pkg-config.
set -euo pipefail
mkdir -p "${1:?usage: $0 DIR}"
to=$(cd "$1" && pwd)
SDL2=${SDL2_VERSION:-2.32.10}
SDL2_SUM=${SDL2_SHA256:-5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165}
EPOXY=${EPOXY_VERSION:-1.5.10}
EPOXY_SUM=${EPOXY_SHA256:-072cda4b59dd098bba8c2363a6247299db1fa89411dc221c8b81b8ee8192e623}
done_="SDL2 $SDL2, libepoxy $EPOXY"
[ "$(cat "$to/built.txt" 2> /dev/null)" != "$done_" ] || { echo "$to: $done_"; exit 0; }
work=$to/src
rm -rf "$work" && mkdir -p "$work" && cd "$work"
curl -sSLfo sdl2.tar.gz "https://github.com/libsdl-org/SDL/releases/download/release-$SDL2/SDL2-$SDL2.tar.gz"
echo "$SDL2_SUM  sdl2.tar.gz" | sha256sum -c
curl -sSLfo epoxy.tar.xz "https://download.gnome.org/sources/libepoxy/${EPOXY%.*}/libepoxy-$EPOXY.tar.xz"
echo "$EPOXY_SUM  epoxy.tar.xz" | sha256sum -c
tar xzf sdl2.tar.gz && tar xJf epoxy.tar.xz

cmake -S "SDL2-$SDL2" -B sdl2 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=Windows \
    -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres \
    -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF "-DCMAKE_INSTALL_PREFIX=$to"
cmake --build sdl2 && cmake --install sdl2 > /dev/null

cat > mingw.ini << END
[binaries]
c = 'x86_64-w64-mingw32-gcc'
ar = 'x86_64-w64-mingw32-ar'
strip = 'x86_64-w64-mingw32-strip'
windres = 'x86_64-w64-mingw32-windres'
[host_machine]
system = 'windows'
cpu_family = 'x86_64'
cpu = 'x86_64'
endian = 'little'
END
meson setup epoxy "libepoxy-$EPOXY" --cross-file mingw.ini --prefix "$to" --libdir lib --buildtype release \
    -Ddefault_library=static -Dtests=false -Degl=no -Dglx=no -Dx11=false
meson compile -C epoxy && meson install -C epoxy > /dev/null

mkdir -p "$to/licenses"
cp "SDL2-$SDL2/LICENSE.txt" "$to/licenses/SDL2-LICENSE.txt"
cp "libepoxy-$EPOXY/COPYING" "$to/licenses/libepoxy-COPYING.txt"
# (MinGW-w64's own runtime and winpthreads, linked in too)
gcc=$(x86_64-w64-mingw32-gcc -print-file-name=libwinpthread.a)
doc=$(cd "$(dirname "$(realpath "$gcc")")/../.." && pwd)/share/doc
cp "$doc/mingw-w64-x86-64-dev/copyright" "$to/licenses/mingw-w64-copyright.txt"
cd "$to" && rm -rf "$work" && echo "$done_" > built.txt
