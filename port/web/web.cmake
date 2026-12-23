# WebAssembly (emcmake cmake ...; docs/PORT.md, "In the browser"): `node`,
# headless, for the tests (node's files, no SDL), or `web`, the page
# (port/web/shell.html: SDL2's canvas, WebGL 2, the disc and the card in the
# browser's storage).  Included by port/CMakeLists.txt when emcc compiles.
# From FutureTankSR's port/CMakeLists.txt (the same author: NOTICES.md).
set(PORT_WASM_TARGET node CACHE STRING "the WebAssembly build's host: node or web")
set_property(CACHE PORT_WASM_TARGET PROPERTY STRINGS node web)
if(NOT PORT_WASM_TARGET MATCHES "^(node|web)$")
    message(FATAL_ERROR "PORT_WASM_TARGET is node or web, not ${PORT_WASM_TARGET}")
endif()
if(PORT_WASM_TARGET STREQUAL "node")
    set(PORT_SDL OFF CACHE BOOL "" FORCE)
else()
    set(PORT_SDL ON CACHE BOOL "" FORCE)
endif()

# for the tests too: a stack as large as Linux's (the default 64 KiB runs
# over into the data), -O2 at the link (without it emcc runs no wasm-opt)
add_link_options(-O2 -sSTACK_SIZE=8MB -sINITIAL_MEMORY=64MB -sALLOW_MEMORY_GROWTH=1)
if(PORT_WASM_TARGET STREQUAL "node")
    add_link_options(-sNODERAWFS=1 -sEXIT_RUNTIME=1 -sENVIRONMENT=node)
endif()

# The page's TypeScript (docs/PORT.md, "In the browser"): tsc, installed with
# `npm ci` in the repository's root.  port_tsc(OUT_VAR DIR FILES...): the
# project DIR's scripts compiled into the build folder, in the order given
function(port_tsc out dir)
    find_program(PORT_TSC tsc HINTS ${PORT}/../node_modules/.bin NO_DEFAULT_PATH
        DOC "The TypeScript compiler (npm ci in the repository's root)")
    if(NOT PORT_TSC)
        message(FATAL_ERROR "The page's TypeScript needs tsc: run `npm ci` in the repository's root "
            "(${PORT}/..), then configure again")
    endif()
    set(to ${CMAKE_CURRENT_BINARY_DIR}/js)
    set(js)
    file(GLOB declarations CONFIGURE_DEPENDS ${PORT}/${dir}/*.d.ts)
    set(deps ${PORT}/${dir}/tsconfig.json ${PORT}/web/emscripten.d.ts ${PORT}/host/host_lib.d.ts ${declarations})
    foreach(ts ${ARGN})
        list(APPEND deps ${PORT}/${dir}/${ts}.ts)
        list(APPEND js ${to}/${dir}/${ts}.js)
    endforeach()
    add_custom_command(OUTPUT ${js}
        COMMAND ${PORT_TSC} -p ${PORT}/${dir}/tsconfig.json --rootDir ${PORT} --outDir ${to}
        DEPENDS ${deps}
        COMMENT "Compiling port/${dir}'s TypeScript"
        VERBATIM)
    set(${out} ${js} PARENT_SCOPE)
endfunction()

# the page's part of the program
function(port_web target)
    # (a call through another type than the function's own traps here: the
    # linker's word that no direct call is one)
    target_link_options(${target} PRIVATE --profiling-funcs -Wl,--fatal-warnings)
    if(PORT_WASM_TARGET STREQUAL "node")
        return()
    endif()
    # The game is one blocking loop (VSync waits for the next vertical
    # blank): Asyncify unwinds it at each wait to give the browser its turn.
    # (Binaryen's inlining of functions with one caller capped: an unwind
    # walks every frame on the stack.)  main() runs once the disc is there.
    target_sources(${target} PRIVATE ${PORT}/host/web.c ${PORT}/host/web_sound.c)
    # the functions they declare without a body: emcc --js-libraries
    port_tsc(libs host web_lib audio_lib)
    # the page: shell.html with its script (web/tsconfig.json's order)
    port_tsc(scripts web page keys touch disc storage net game)
    set(shell ${CMAKE_CURRENT_BINARY_DIR}/shell.html)
    string(REPLACE ";" "$<SEMICOLON>" list "${scripts}")
    add_custom_command(OUTPUT ${shell}
        COMMAND ${CMAKE_COMMAND} -DSHELL=${PORT}/web/shell.html -DOUT=${shell} "-DSCRIPTS=${list}"
            -P ${PORT}/web/inline_script.cmake
        DEPENDS ${PORT}/web/shell.html ${PORT}/web/inline_script.cmake ${scripts}
        COMMENT "The page: shell.html with its script"
        VERBATIM)
    add_custom_target(port_page DEPENDS ${shell} ${libs})
    add_dependencies(${target} port_page)
    foreach(lib ${libs})
        target_link_options(${target} PRIVATE --js-library=${lib})
    endforeach()
    target_link_options(${target} PRIVATE -sASYNCIFY -sASYNCIFY_STACK_SIZE=65536
        -sBINARYEN_EXTRA_PASSES=--one-caller-inline-max-function-size=200
        -sENVIRONMENT=web -lidbfs.js -sFORCE_FILESYSTEM -sINVOKE_RUN=0 -sEXIT_RUNTIME=0
        -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2
        -sEXPORTED_RUNTIME_METHODS=callMain,FS,IDBFS,ENV,HEAPU8,UTF8ToString,stringToNewUTF8
        -sEXPORTED_FUNCTIONS=_main,_malloc,_free
        --shell-file ${shell})
    # c20h25n3o-<v>.html, .js, .wasm: the page loads the module of the
    # disc's version, so the three versions' sit beside one page
    set_target_properties(${target} PROPERTIES SUFFIX ".html" OUTPUT_NAME c20h25n3o-${PORT_VERSION})
    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS ${shell} ${libs})
endfunction()
