# Notices

This project's own code is licensed under the GNU Affero General Public
License, version 3 or later: see [LICENSE](LICENSE).

Nothing of the game's data, and nothing of Sony's, is in the repository:
the discs are the user's own, and Psy-Q's library signatures are fetched by
`make setup` into a directory git ignores (docs/LIBRARIES.md).

| Component | Where it is | Terms |
| --- | --- | --- |
| FutureTankSR (a decompilation and port of Steel Reign) and MechaJudgeLA (Future Cop: L.A.P.D.): the disc, split, link and library tools, the picture, sound and movie codecs (`images.py`, `vag.py`, `movie.py`) | adapted in `tools/`, `Makefile` | AGPL-3.0, same author |
| The siblings' ports, FutureTankSR's and MechaJudgeLA's (which is after FutureTankSR's): the CMake build, the GTE, the GPU's two renderers, the SPU, the MDEC, XA, the Psy-Q libraries over them, the host, their tests, `host/timing.c`, `state_layout.py` (after `exe_data.py`), `timing_hooks.py` (after `port_hooks.py`) and `program_vars.py` (after `game_vars.py`) | adapted in `port/` to N2O's libraries, disc and three programs | AGPL-3.0, same author |
| MechaJudgeLA's packages and page: the packages' workflow, their tools and checks, the disc's storage in the browser, Firefox and WebKit in the page's test | adapted in `.github/workflows/build.yml`, `port/tools/` (`appimage.py`, `disc_free_check.py`, `handover_check.py`, `make_icon.py`, `cross-macos.cmake`, `ci/`), `port/res/`, `port/web/disc.ts`, `web_check.mts` | AGPL-3.0, same author |
| FutureTankSR's page: the browser's side of the host, the page and its script, their build and test, `no_js_check.py`, `package.json` | adapted in `port/web/`, `port/host/web*`, `audio_lib.ts`, `host_lib.d.ts`, `port/tools/` | AGPL-3.0, same author |
| Fuse64 and DozerEncore, through FutureTankSR: the window, screenshots, keys and frame hash; the OpenGL context and picture; the page's storage and its sound worklet; the online session and transport | `port/host/`, `port/web/`, `port/net/`, `port/tools/signal_server.py` | AGPL-3.0, same author |
| libdatachannel (optional: the online transport, natively), with libjuice or libnice, usrsctp and plog | linked from the system, or fetched by CMake (`PORT_NETPLAY=FETCH`); its C header's declarations in `port/net/web/rtc/rtc.h`, else not in the repository | MPL-2.0; MPL-2.0 or LGPL-2.1/MPL-1.1; BSD-3-Clause; MIT |
| OpenSSL 3 (libdatachannel's) | linked from the system, not in the repository | Apache-2.0 |
| matchbox (its signaling protocol) | spoken by `port/net/rtc.c` and `signal_server.py`; no code of it here | MIT or Apache-2.0 |
| SDL2 (optional: the window, sound and input) | linked from the system, in a package inside it or linked in, or Emscripten's port of it in the page; not in the repository | zlib |
| libepoxy (optional: the OpenGL renderer) | linked from the system, in a package inside it or linked in; not in the repository | MIT |
| MinGW-w64's runtime with winpthreads, and GCC's (the Windows package's programs) | linked in by the builder's compiler, not in the repository | ZPL-2.1, MIT and others (the package's `licenses/`); GPL-3.0 with the GCC runtime library exception |
| Emscripten (the page's build; its runtime, musl and compiler-rt are in the page's module) | installed by the builder, not in the repository | MIT / NCSA; MIT; Apache-2.0 with LLVM exceptions |
| TypeScript, Playwright, @types/node (the page's compiler and test) | installed by `npm ci` into `node_modules/`, not in the repository | Apache-2.0, Apache-2.0, MIT |
| PCSX-ReARMed: `tools/pcsx_*.patch` change its source, which `tools/get_psx_core.sh` fetches and builds into `build/tools/` for the shift check | the patches in `tools/`; the core isn't in the repository | GPL-2.0 or later |
| asm-differ, m2c, decomp-permuter, maspsx | submodules in `tools/` | their own licences |
