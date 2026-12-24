# C20H25N3O, a port of N2O: Nitrous Oxide (PlayStation, 1998) built from this
# decompilation.  See docs/PORT.md.
#
#   cmake -S port -B build/port-us -G Ninja -DPORT_VERSION=us
#   cmake --build build/port-us
#   ctest --test-dir build/port-us
#
# The game's three programs, the port's Psy-Q libraries (port/psyq, port/gte,
# port/gpu, port/spu, port/mdec, port/xa) and the host (port/host) are
# compiled as ordinary C by the host's compiler, clang or gcc, with its
# pointer size, into one program.  Adapted from
# MechaJudgeLA's and FutureTankSR's port/CMakeLists.txt (the same author:
# NOTICES.md).
cmake_minimum_required(VERSION 3.20)
project(c20h25n3o C)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE AND EMSCRIPTEN)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "the build type" FORCE) # (DWARF limits what wasm-opt does)
elseif(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "the build type" FORCE)
endif()

set(PORT_VERSION us CACHE STRING "the version to build: us or eu")
set_property(CACHE PORT_VERSION PROPERTY STRINGS us eu)
if(NOT PORT_VERSION MATCHES "^(us|eu)$")
    message(FATAL_ERROR "PORT_VERSION is us or eu, not ${PORT_VERSION}")
endif()
string(TOUPPER "VERSION_${PORT_VERSION}" PORT_VERSION_DEFINE)
option(PORT_SDL "a window, sound and input (SDL2); off: headless only" ON)
option(PORT_GL "the OpenGL 3.3 renderer (libepoxy; needs PORT_SDL)" ON)
option(PORT_STATIC "SDL2 and libepoxy linked into the program (Windows' way)" ${WIN32})
option(PORT_SANITIZE "AddressSanitizer and UndefinedBehaviorSanitizer, for the game and the host" OFF)
option(PORT_MSAN "MemorySanitizer (clang, PORT_SDL=OFF): what is read and was never set; it goes on after a report" OFF)
set(PORT_MDEC_PCSX "" CACHE PATH "PCSX-ReARMed's libpcsxcore, for the emulator's own MDEC in the port (make port-check only)")
option(PORT_COVERAGE "which of the game's lines have run (gcc's gcov; port/tools/coverage.py)" OFF)
option(PORT_TIMING "--timing and --state-check: n2o against a run in an emulator (docs/PORT.md)" OFF)
option(PORT_GAME "the program itself; off: the libraries and their tests only" ON)

get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(PORT ${CMAKE_CURRENT_SOURCE_DIR})
set(GEN ${CMAKE_CURRENT_BINARY_DIR}/gen)
file(MAKE_DIRECTORY ${GEN})
# (the decompilation's headers, Psy-Q's among them)
set(PORT_GAME_INCLUDE ${ROOT}/include CACHE PATH "where common.h and psyq/ are")
find_package(Python3 REQUIRED COMPONENTS Interpreter)
if(EMSCRIPTEN)
    include(${PORT}/web/web.cmake)
elseif(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(WARNING "a host with ${CMAKE_SIZEOF_VOID_P}-byte pointers: the port is written for 64-bit (LP64) hosts first")
endif()
enable_testing()
if(WIN32)
    # one file each: MinGW's runtime inside (winpthreads has clock_gettime
    # and nanosleep), and no link time in the headers, so that a build is the
    # same every time
    add_link_options(-static)
    if(NOT CMAKE_C_COMPILER_TARGET MATCHES "windows-gnu$") # (zig's MinGW has both its own way)
        add_link_options(-Wl,--no-insert-timestamp)
        link_libraries(-l:libwinpthread.a)
    endif()
    link_libraries(comdlg32)
    # (%zu: Windows' own printf before the UCRT has none)
    add_compile_definitions(__USE_MINGW_ANSI_STDIO=1)
endif()

# for everything: the version, the host's C
set(PORT_DEFS TARGET_PC ${PORT_VERSION_DEFINE}=1 PORT_VERSION_NAME="${PORT_VERSION}")
# (locals start zeroed, so that a read of an unset one is the same on every run)
set(PORT_C_FLAGS -fsigned-char -fno-strict-aliasing -fwrapv -ffp-contract=off -fno-common
    -ftrivial-auto-var-init=zero)
if(WIN32)
    list(APPEND PORT_C_FLAGS -mno-ms-bitfields) # (the disc's structs have bitfields, laid out as GCC does)
endif()
if(PORT_SANITIZE)
    # (not null: the game takes the address of a field at 0 of objects that
    # may be NULL, to compare it; a real access to one stops the run anyway)
    list(APPEND PORT_C_FLAGS -fsanitize=address,undefined -fno-sanitize=null -fno-omit-frame-pointer)
    if(CMAKE_C_COMPILER_ID MATCHES Clang)
        # (OpenEvent()'s handlers are declared without the argument they get)
        list(APPEND PORT_C_FLAGS -fno-sanitize=function)
    endif()
    add_link_options(-fsanitize=address,undefined)
elseif(PORT_MSAN)
    list(REMOVE_ITEM PORT_C_FLAGS -ftrivial-auto-var-init=zero)
    list(APPEND PORT_C_FLAGS -fsanitize=memory -fsanitize-recover=memory -fsanitize-memory-track-origins
        -fsanitize-ignorelist=${PORT}/msan_ignore.txt -fno-omit-frame-pointer)
    add_link_options(-fsanitize=memory)
endif()

# ---- the Psy-Q libraries the game calls ----
add_library(psyq_headers INTERFACE)
target_compile_definitions(psyq_headers INTERFACE ${PORT_DEFS})
target_include_directories(psyq_headers INTERFACE ${PORT_GAME_INCLUDE} ${PORT}/include)
find_library(MATH_LIBRARY m)
# port_library(name sources...): one of them, its directory on the path
function(port_library name)
    list(TRANSFORM ARGN PREPEND ${PORT}/ OUTPUT_VARIABLE srcs)
    add_library(${name} STATIC ${srcs})
    get_filename_component(dir ${CMAKE_CURRENT_SOURCE_DIR}/${ARGV1} DIRECTORY)
    target_include_directories(${name} PUBLIC ${dir})
    target_link_libraries(${name} PUBLIC psyq_headers)
    if(MATH_LIBRARY)
        target_link_libraries(${name} PUBLIC ${MATH_LIBRARY})
    endif()
    target_compile_options(${name} PRIVATE -std=gnu11 ${PORT_C_FLAGS} -Wall -Wextra -Wno-unused-parameter)
endfunction()
port_library(port_timing psyq/timing.c)
link_libraries(port_timing)
port_library(psx_gte gte/gte.c gte/gte_macros.c gte/gte_precise.c gte/libgte.c)
port_library(psx_gpu gpu/gpu.c gpu/gpu_soft.c gpu/libgpu.c)
port_library(psx_spu spu/spu.c spu/resample.c spu/libspu.c)
if(PORT_MDEC_PCSX)
    # (the emulator's arithmetic, so that the movies' pictures are to be equal)
    port_library(psx_mdec mdec/libpress.c mdec/vlc.c mdec/str.c mdec/tests/mdec_pcsx.c)
    set_source_files_properties(${PORT}/mdec/tests/mdec_pcsx.c PROPERTIES
        COMPILE_DEFINITIONS "MDEC_PCSX_SOURCE=\"${PORT_MDEC_PCSX}/mdec.c\"" COMPILE_OPTIONS "-w")
else()
    port_library(psx_mdec mdec/mdec.c mdec/vlc.c mdec/str.c mdec/libpress.c)
endif()
port_library(psx_xa xa/xa.c)
port_library(psyq psyq/libapi.c psyq/libetc.c psyq/libcd.c psyq/libcd_stream.c psyq/libcard.c
    psyq/bu.c psyq/libc.c psyq/libtap.c)
target_link_libraries(psyq PUBLIC psx_mdec psx_spu psx_xa)
set(PSYQ_LIBS port_timing psyq psx_gte psx_gpu psx_spu psx_mdec psx_xa)

# ---- the libraries' tests (none needs a disc): ctest ----
# port_test(name source libraries...): and ${name}_args, what it is given
function(port_test name src)
    if(PORT_WASM_TARGET STREQUAL "web")
        return() # (they are node's: port/web/web.cmake)
    endif()
    add_executable(test_${name} ${PORT}/${src})
    target_link_libraries(test_${name} PRIVATE ${ARGN})
    target_compile_options(test_${name} PRIVATE -std=gnu11 ${PORT_C_FLAGS} -Wall)
    add_test(NAME ${name} COMMAND test_${name} ${${name}_args})
endfunction()
port_test(gpu gpu/tests/test_gpu.c psx_gpu)
port_test(spu spu/tests/test_spu.c psx_spu)
port_test(mdec mdec/tests/test_mdec.c psx_mdec)
port_test(gte tests/test_gte.c psx_gte)
set(gte_macros_args ${PORT_GAME_INCLUDE}/psyq/gte.h)
port_test(gte_macros tests/test_gte_macros.c psx_gte)
port_test(xa xa/tests/test_xa.c psx_xa)

# ---- SDL and OpenGL ----
if(PORT_SDL AND EMSCRIPTEN)
    # (emscripten's own SDL2)
    add_library(port_sdl INTERFACE)
    target_compile_definitions(port_sdl INTERFACE PORT_HAVE_SDL PORT_WEB)
    target_compile_options(port_sdl INTERFACE -sUSE_SDL=2)
    target_link_options(port_sdl INTERFACE -sUSE_SDL=2)
elseif(PORT_SDL)
    find_package(SDL2 REQUIRED)
    add_library(port_sdl INTERFACE)
    target_compile_definitions(port_sdl INTERFACE PORT_HAVE_SDL)
    if(PORT_STATIC)
        if(NOT TARGET SDL2::SDL2-static)
            message(FATAL_ERROR "PORT_STATIC needs SDL2's static library (SDL2::SDL2-static)")
        endif()
        target_link_libraries(port_sdl INTERFACE SDL2::SDL2-static)
    elseif(TARGET SDL2::SDL2)
        target_link_libraries(port_sdl INTERFACE SDL2::SDL2)
    else()
        target_include_directories(port_sdl INTERFACE ${SDL2_INCLUDE_DIRS})
        target_link_libraries(port_sdl INTERFACE ${SDL2_LIBRARIES})
    endif()
endif()
if(PORT_GL AND PORT_SDL)
    if(NOT EMSCRIPTEN AND NOT APPLE) # (macOS: the system's OpenGL, gpu/gl_api.h)
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(EPOXY REQUIRED IMPORTED_TARGET epoxy)
    endif()
    port_library(psx_gpu_gl gpu/gpu_gl.c gpu/gl_wide.c gpu/gl_scene.c gpu/gl_precise.c)
    target_include_directories(psx_gpu_gl PUBLIC ${PORT}/gte)
    target_compile_definitions(psx_gpu_gl PUBLIC PORT_HAVE_GL)
    if(APPLE)
        target_link_libraries(psx_gpu_gl PUBLIC "-framework OpenGL")
    elseif(PORT_STATIC)
        # (its header's declarations are a DLL's otherwise)
        find_library(EPOXY_STATIC_LIBRARY NAMES libepoxy.a HINTS ${EPOXY_LIBRARY_DIRS} REQUIRED)
        target_include_directories(psx_gpu_gl PUBLIC ${EPOXY_INCLUDE_DIRS})
        target_compile_definitions(psx_gpu_gl PUBLIC EPOXY_PUBLIC=extern)
        target_link_libraries(psx_gpu_gl PUBLIC ${EPOXY_STATIC_LIBRARY})
    elseif(NOT EMSCRIPTEN)
        target_link_libraries(psx_gpu_gl PUBLIC PkgConfig::EPOXY)
    endif()
endif()
if(PORT_GL AND PORT_SDL AND NOT EMSCRIPTEN)
    port_test(gl gpu/tests/test_gl.c psx_gpu_gl psx_gpu port_sdl)
    set_tests_properties(gl PROPERTIES SKIP_RETURN_CODE 77)
    # a GPU recording (--gpulog) through both renderers (docs/PORT.md)
    add_executable(gl_replay gpu/tools/gl_replay.c)
    target_link_libraries(gl_replay PRIVATE psx_gpu_gl psx_gpu port_sdl)
    target_compile_options(gl_replay PRIVATE -std=gnu11 ${PORT_C_FLAGS} -Wall)
endif()

# ---- the host's parts that need no game, and their test ----
# (the original discs' tracks' sha1: n2o.<v>.sha1's .bins, in order)
set(DISC_SUMS "/* the original discs' tracks (n2o.<v>.sha1) */\n#define DISC_TRACKS 11\n")
foreach(v us eu)
    file(STRINGS ${ROOT}/n2o.${v}.sha1 lines REGEX "\\.bin$")
    list(LENGTH lines n)
    if(NOT n EQUAL 11)
        message(FATAL_ERROR "n2o.${v}.sha1: ${n} tracks, not 11")
    endif()
    string(APPEND DISC_SUMS "static const char *const disc_sums_${v}[DISC_TRACKS] = {\n")
    foreach(line ${lines})
        string(SUBSTRING "${line}" 0 40 sum)
        string(APPEND DISC_SUMS "    \"${sum}\",\n")
    endforeach()
    string(APPEND DISC_SUMS "};\n")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ROOT}/n2o.${v}.sha1)
endforeach()
file(CONFIGURE OUTPUT ${GEN}/disc_sums.h CONTENT "${DISC_SUMS}" @ONLY)
add_library(port_host STATIC host/paths.c host/settings.c host/sha1.c host/zip.c host/disc.c host/discfind.c host/beside.c
    host/cards.c host/input.c host/intro.c host/pace.c host/drift.c)
target_include_directories(port_host PUBLIC ${PORT}/host ${GEN})
target_link_libraries(port_host PUBLIC psyq_headers)
if(PORT_SDL)
    target_link_libraries(port_host PUBLIC port_sdl)
endif()
if(MATH_LIBRARY)
    target_link_libraries(port_host PUBLIC ${MATH_LIBRARY})
endif()
port_test(pace tests/test_pace.c port_host)
if(NOT EMSCRIPTEN AND NOT WIN32) # (its link is UDP between two of this machine's)
    port_test(net tests/test_net.c)
    target_sources(test_net PRIVATE ${PORT}/net/session.c ${PORT}/net/link.c ${PORT}/net/rtc.c)
    target_link_libraries(test_net PRIVATE psyq_headers)
endif()
port_test(host tests/test_host.c port_host)
target_compile_options(port_host PRIVATE -std=gnu11 ${PORT_C_FLAGS} -Wall -Wextra -Wno-unused-parameter)

# the memory cards, the controllers and the CD drive's commands, without a disc
port_test(card tests/test_card.c psyq)
port_test(cd tests/test_cd.c psyq)
port_test(tap tests/test_tap.c)
if(TARGET test_tap) # (not in the page's build)
    target_sources(test_card PRIVATE tests/no_host.c)
    target_compile_definitions(test_card PRIVATE TEST_CARD)
    target_sources(test_cd PRIVATE tests/no_host.c)
    target_compile_definitions(test_cd PRIVATE TEST_CD)
    target_sources(test_tap PRIVATE psyq/libtap.c)
    target_link_libraries(test_tap PRIVATE psyq_headers)
endif()
# the libraries beside Sony's own, from the player's disc (make extract leaves
# its files here); skipped without them
if(NOT EMSCRIPTEN AND CMAKE_C_BYTE_ORDER STREQUAL "LITTLE_ENDIAN")
    set(PORT_DISC_FILES ${ROOT}/assets/disc/files CACHE PATH "the files of the player's disc, for the test psyq_asm")
    set(psyq_asm_args ${PORT_VERSION} ${PORT_DISC_FILES} ${ROOT}/config)
    port_test(psyq_asm tests/test_psyq_asm.c ${PSYQ_LIBS})
    target_sources(test_psyq_asm PRIVATE tests/r3000.c tests/no_host.c)
    set_tests_properties(psyq_asm PROPERTIES SKIP_RETURN_CODE 77)
endif()

# ---- an emulator's recordings (tools/src/psx_run.c's $PSX_RUN_GPULOG,
# $PSX_RUN_SPULOG) through the renderers and the SPU (docs/PORT.md) ----
if(NOT EMSCRIPTEN)
    add_executable(gpu_replay gpu/tools/gpu_replay.c)
    target_link_libraries(gpu_replay PRIVATE psx_gpu)
    target_compile_options(gpu_replay PRIVATE -std=gnu11 -O2 -Wall)
    # (two recordings' pictures compared, for tools/port_check.py)
    add_executable(gpu_pictures gpu/tools/gpu_pictures.c)
    target_link_libraries(gpu_pictures PRIVATE psx_gpu)
    target_compile_options(gpu_pictures PRIVATE -std=gnu11 -O2 -Wall)
    # (what two recordings' GPUs were fed, for tools/state_check.py)
    add_executable(gpu_stream gpu/tools/gpu_stream.c)
    target_compile_options(gpu_stream PRIVATE -std=gnu11 -O2 -Wall)
    # (what two runs' SPUs were fed, for the same)
    add_executable(spu_check tools/spu_check.c)
    target_compile_options(spu_check PRIVATE -std=gnu11 -O2 -Wall)
    add_executable(spu_replay spu/tools/spu_replay.c)
    target_link_libraries(spu_replay PRIVATE psx_spu) # (for the include path: spu.c is inside)
    target_compile_options(spu_replay PRIVATE -std=gnu11 -O2 -Wall)
endif()

if(PORT_GAME)

# ---- the game's three programs (docs/PORT.md, "The three programs") ----
# as written for GCC 2.7.2 (gnu89), errors for what a 64-bit host must not
# get wrong (pointers as integers, a missing prototype)
set(GAME_DEFS ${PORT_DEFS} NON_MATCHING)
set(GAME_INCLUDES ${PORT_GAME_INCLUDE} ${PORT}/include ${PORT}/gte)
set(GAME_FLAGS -std=gnu89 ${PORT_C_FLAGS} -include ${PORT}/include/program_names.h
    -Wall -Wno-unused -Wno-missing-braces -Wno-uninitialized
    -Wno-parentheses -Wno-pointer-sign -Wno-tautological-compare -Wno-array-bounds -Wno-return-type -Wno-char-subscripts
    -Werror=incompatible-pointer-types -Werror=int-conversion -Werror=implicit-function-declaration
    -Werror=pointer-to-int-cast -Werror=int-to-pointer-cast)
if(CMAKE_C_COMPILER_ID MATCHES "Clang")
    list(APPEND GAME_FLAGS -Wno-sometimes-uninitialized -Wno-incompatible-pointer-types-discards-qualifiers
        -Wno-deprecated-non-prototype -Wno-visibility)
    # (the C is read through clang's AST, whatever compiles it)
    set(PORT_AST_CLANG ${CMAKE_C_COMPILER} CACHE FILEPATH "the clang program_vars.py reads the C with")
else()
    list(APPEND GAME_FLAGS -Wno-maybe-uninitialized -Wno-return-mismatch -Wno-multichar -Wno-discarded-qualifiers
        -Wno-discarded-array-qualifiers -Wno-stringop-overflow -Wno-stringop-overread
        -Wno-builtin-declaration-mismatch -Wno-address -Wno-misleading-indentation -Wno-unknown-warning-option)
    find_program(PORT_AST_CLANG clang REQUIRED DOC "the clang program_vars.py reads the C with")
endif()
# (macOS: the SDK that CMake gives its own compiles)
set(AST_ENV)
if(APPLE AND IS_ABSOLUTE "${CMAKE_OSX_SYSROOT}")
    set(AST_ENV ${CMAKE_COMMAND} -E env SDKROOT=${CMAKE_OSX_SYSROOT})
endif()
file(GLOB_RECURSE GAME_HEADERS CONFIGURE_DEPENDS ${PORT_GAME_INCLUDE}/*.h ${PORT}/include/*.h)
set(PROGRAMS)
set(PROGRAMS_DECLARED "")
set(PROGRAMS_LISTED "")

# port_program(name file sources...): one of the three, `file` its executable
# on the disc ("" for SYSTEM.CNF's); standin_<name>: the tests'; each file through gen/vars/<name>/,
# which adds the table of its variables (tools/program_vars.py)
function(port_program name file)
    set(vars)
    foreach(src ${ARGN})
        get_filename_component(base ${src} NAME)
        list(APPEND vars ${GEN}/vars/${name}/${base})
    endforeach()
    # (as the game's own compiler: docs/DECOMPILING.md)
    if(name STREQUAL new)
        set(char -fsigned-char)
    else()
        set(char -funsigned-char)
    endif()
    set(flags -std=gnu89 -Wno-return-type ${char} -DPORT_PROGRAM=${name}
        -include ${PORT}/include/program_names.h)
    if(WIN32)
        list(APPEND flags -mno-ms-bitfields)
    endif()
    list(TRANSFORM GAME_DEFS PREPEND -D OUTPUT_VARIABLE defs)
    list(TRANSFORM GAME_INCLUDES PREPEND -I OUTPUT_VARIABLE includes)
    set(all ${flags} ${defs} ${includes})
    list(TRANSFORM all PREPEND --flag=)
    add_custom_command(OUTPUT ${vars} ${GEN}/vars/${name}/tables.c
        COMMAND ${AST_ENV} ${Python3_EXECUTABLE} ${PORT}/tools/program_vars.py --program ${name} --gen ${GEN}
            --clang ${PORT_AST_CLANG} ${all} ${ARGN}
        DEPENDS ${ARGN} ${GAME_HEADERS} ${PORT}/tools/program_vars.py ${PORT}/gte/gte_macros.h
        COMMENT "port/tools/program_vars.py: ${name}'s variables"
        COMMAND_EXPAND_LISTS VERBATIM)
    add_library(program_${name} OBJECT ${vars} ${GEN}/vars/${name}/tables.c)
    target_compile_definitions(program_${name} PRIVATE ${GAME_DEFS} PORT_PROGRAM=${name})
    target_include_directories(program_${name} PRIVATE ${GAME_INCLUDES})
    target_compile_options(program_${name} PRIVATE ${GAME_FLAGS} ${char})
    set(PROGRAMS ${PROGRAMS} ${name} PARENT_SCOPE)
    if(file STREQUAL "")
        set(file NULL)
    else()
        set(file "\"\\\\${file}\"")
    endif()
    set(PROGRAMS_DECLARED "${PROGRAMS_DECLARED}extern const PortGameVar *const port_vars_${name}[];
s32 port_start_${name}(s32 argc, char **argv);
" PARENT_SCOPE)
    set(standins 0)
    if(name MATCHES "^standin_")
        set(standins 1)
    endif()
    string(REPLACE "standin_" "" shown ${name})
    set(PROGRAMS_LISTED "${PROGRAMS_LISTED}    { ${standins}, \"${shown}\", ${file}, port_start_${name}, port_vars_${name} },
" PARENT_SCOPE)
endfunction()
set(SRC ${ROOT}/src)
port_program(boot "" ${SRC}/boot/2F1C.c)
port_program(new "NEW.EXE$<SEMICOLON>1" ${SRC}/new/AEC.c ${SRC}/new/1420.c ${SRC}/new/1E54.c)
file(GLOB N2O_SOURCES CONFIGURE_DEPENDS ${SRC}/n2o/*.c)
port_program(n2o "N2O.EXE$<SEMICOLON>1" ${N2O_SOURCES} ${PORT}/game/controls.c)
# (--standins: for the tests, which have no disc of the game's)
if(PORT_TIMING)
    # (where in the game's work an interrupt came: host/timing.c)
    target_compile_options(program_n2o PRIVATE -finstrument-functions)
endif()
if(PORT_COVERAGE)
    foreach(p boot new n2o)
        target_compile_options(program_${p} PRIVATE --coverage -O0)
    endforeach()
endif()
port_program(standin_boot "" ${PORT}/standin/boot/main.c)
port_program(standin_new "NEW.EXE$<SEMICOLON>1" ${PORT}/standin/new/main.c)
port_program(standin_n2o "N2O.EXE$<SEMICOLON>1" ${PORT}/standin/n2o/main.c)
file(GENERATE OUTPUT ${GEN}/programs.c CONTENT "/* Generated by port/CMakeLists.txt: the game's programs (port/include/programs.h). */
#include \"programs.h\"

${PROGRAMS_DECLARED}
const PortProgram port_programs[] = {
${PROGRAMS_LISTED}};
const int port_programs_count = sizeof(port_programs) / sizeof(port_programs[0]);
")

# the programs' data that is no C: where it is on the disc
file(GLOB PROGRAM_CONFIGS CONFIGURE_DEPENDS ${ROOT}/config/boot/*.txt ${ROOT}/config/new/*.txt ${ROOT}/config/n2o/*.txt)
add_custom_command(OUTPUT ${GEN}/program_data.c
    COMMAND ${Python3_EXECUTABLE} ${PORT}/tools/program_data.py --version ${PORT_VERSION} --config ${ROOT}/config
        --out ${GEN}/program_data.c
    DEPENDS ${PORT}/tools/program_data.py ${PROGRAM_CONFIGS}
    COMMENT "port/tools/program_data.py" VERBATIM)

# ---- the host ----
add_executable(c20h25n3o
    host/main.c host/programs.c host/video.c host/video_gl.c host/overlay.c host/precise.c host/compose.c n2o/scene.c host/audio.c
    host/spulog.c host/program_data.c ${GEN}/programs.c ${GEN}/program_data.c)
# (it calls n2o's own functions: the names and the char they have)
set_source_files_properties(n2o/scene.c PROPERTIES COMPILE_OPTIONS "-funsigned-char;-Wno-unused-function;-Wno-parentheses")
foreach(p ${PROGRAMS})
    target_sources(c20h25n3o PRIVATE $<TARGET_OBJECTS:program_${p}>)
endforeach()
target_compile_options(c20h25n3o PRIVATE -std=gnu11 ${PORT_C_FLAGS} -Wall -Wextra -Wno-unused-parameter)
if(PORT_TIMING)
    target_sources(c20h25n3o PRIVATE host/timing.c host/state_check.c)
    target_compile_definitions(c20h25n3o PRIVATE PORT_TIMING)
endif()
if(PORT_COVERAGE)
    target_link_options(c20h25n3o PRIVATE --coverage)
endif()
if(WIN32)
    # (the icon, and that paths are UTF-8)
    enable_language(RC)
    target_sources(c20h25n3o PRIVATE res/c20h25n3o.rc)
    # (n2o's main() alone has 0xE4EA8 bytes of locals)
    target_link_options(c20h25n3o PRIVATE -Wl,--stack,0x800000)
endif()
# (the game's C and the libraries call each other both ways; Apple's linker
# looks through every archive again by itself)
if(APPLE)
    target_link_libraries(c20h25n3o PRIVATE port_host $<$<TARGET_EXISTS:psx_gpu_gl>:psx_gpu_gl> ${PSYQ_LIBS})
else()
    target_link_libraries(c20h25n3o PRIVATE port_host $<$<TARGET_EXISTS:psx_gpu_gl>:psx_gpu_gl>
        -Wl,--start-group ${PSYQ_LIBS} port_host -Wl,--end-group)
endif()
if(EMSCRIPTEN)
    port_web(c20h25n3o)
endif()

# ---- the program's tests: the names, and a run with a made-up disc ----
if(NOT PORT_WASM_TARGET STREQUAL "web")
    set(names_args --nm ${CMAKE_NM})
    if(APPLE)
        list(APPEND names_args --underscore)
    endif()
    foreach(p ${PROGRAMS})
        list(APPEND names_args --program ${p} $<TARGET_OBJECTS:program_${p}>)
    endforeach()
    list(APPEND names_args --libs)
    foreach(lib ${PSYQ_LIBS} port_host)
        list(APPEND names_args $<TARGET_FILE:${lib}>)
    endforeach()
    add_test(NAME program_names COMMAND ${Python3_EXECUTABLE} ${PORT}/tools/program_names.py ${names_args}
        COMMAND_EXPAND_LISTS)
    set(TEST_DISC ${CMAKE_CURRENT_BINARY_DIR}/test-disc)
    add_test(NAME make_disc COMMAND ${Python3_EXECUTABLE} ${PORT}/tools/make_disc.py --version ${PORT_VERSION} ${TEST_DISC})
    set_tests_properties(make_disc PROPERTIES FIXTURES_SETUP disc)
    add_test(NAME programs COMMAND ${Python3_EXECUTABLE} ${PORT}/tools/run_check.py --version ${PORT_VERSION}
        --expect ${PORT}/tests/standin.${PORT_VERSION}.txt --disc ${TEST_DISC}/test.cue --work ${CMAKE_CURRENT_BINARY_DIR}/run-check
        -- ${CMAKE_CROSSCOMPILING_EMULATOR} $<TARGET_FILE:c20h25n3o>)
    set_tests_properties(programs PROPERTIES FIXTURES_REQUIRED disc)
    add_test(NAME discs COMMAND ${Python3_EXECUTABLE} ${PORT}/tools/disc_check.py --version ${PORT_VERSION}
        --work ${CMAKE_CURRENT_BINARY_DIR}/disc-check -- ${CMAKE_CROSSCOMPILING_EMULATOR} $<TARGET_FILE:c20h25n3o>)
    if(PORT_SDL AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT CMAKE_CROSSCOMPILING)
        add_test(NAME first_start COMMAND ${Python3_EXECUTABLE} ${PORT}/tools/first_start_check.py --version ${PORT_VERSION}
            --work ${CMAKE_CURRENT_BINARY_DIR}/first-start -- $<TARGET_FILE:c20h25n3o>)
    endif()
    if(NOT EMSCRIPTEN)
        # (boot's and new's own C, on the player's disc: skipped without)
        add_test(NAME intro COMMAND ${Python3_EXECUTABLE} ${PORT}/tools/intro_check.py --version ${PORT_VERSION}
            --discs ${ROOT}/disc --work ${CMAKE_CURRENT_BINARY_DIR}/intro-check -- ${CMAKE_CROSSCOMPILING_EMULATOR} $<TARGET_FILE:c20h25n3o>)
        set_tests_properties(intro PROPERTIES SKIP_RETURN_CODE 77)
        # (n2o's)
        add_test(NAME game COMMAND ${Python3_EXECUTABLE} ${PORT}/tools/game_check.py --version ${PORT_VERSION}
            --discs ${ROOT}/disc --work ${CMAKE_CURRENT_BINARY_DIR}/game-check -- ${CMAKE_CROSSCOMPILING_EMULATOR} $<TARGET_FILE:c20h25n3o>)
        set_tests_properties(game PROPERTIES SKIP_RETURN_CODE 77)
        # (the same with the port's own pictures as without)
        add_test(NAME enhanced COMMAND ${Python3_EXECUTABLE} ${PORT}/tools/enhanced_check.py --version ${PORT_VERSION}
            --discs ${ROOT}/disc --work ${CMAKE_CURRENT_BINARY_DIR}/enhanced-check -- $<TARGET_FILE:c20h25n3o>)
        set_tests_properties(enhanced PROPERTIES SKIP_RETURN_CODE 77)
        # (the keyboard and the mouse in it)
        add_test(NAME controls COMMAND ${Python3_EXECUTABLE} ${PORT}/tools/controls_check.py --version ${PORT_VERSION}
            --discs ${ROOT}/disc --work ${CMAKE_CURRENT_BINARY_DIR}/controls-check -- ${CMAKE_CROSSCOMPILING_EMULATOR} $<TARGET_FILE:c20h25n3o>)
        set_tests_properties(controls PROPERTIES SKIP_RETURN_CODE 77)
        # (the recordings make port-record makes: skipped without)
        add_test(NAME replay COMMAND ${Python3_EXECUTABLE} ${PORT}/tools/replay_check.py
            --logs ${ROOT}/build/port-rec/${PORT_VERSION} --bin ${CMAKE_CURRENT_BINARY_DIR})
        set_tests_properties(replay PROPERTIES SKIP_RETURN_CODE 77)
    endif()
endif()

endif() # PORT_GAME

if(PORT_SANITIZE)
    # (what the tests and the program leave to the exit isn't lost)
    get_property(tests DIRECTORY PROPERTY TESTS)
    set_tests_properties(${tests} PROPERTIES ENVIRONMENT ASAN_OPTIONS=detect_leaks=0)
endif()
