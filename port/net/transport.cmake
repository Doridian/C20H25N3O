# The online match's transport (FutureTankSR's docs/NETPLAY.md, "The transport"): WebRTC
# data channels and the signaling server's websocket, through libdatachannel
# (MPL-2.0: NOTICES.md), or in the page the browser's own behind the same C
# API (net/web).  Included by port/CMakeLists.txt.  From FutureTankSR's
# port/CMakeLists.txt, which has Fuse64's (the same author: NOTICES.md).
#
#   AUTO   the system's libdatachannel if CMake finds its package
#          (LibDataChannel: -DCMAKE_PREFIX_PATH=...), else none, and
#          --netplay says so; the page: the browser's
#   ON     the system's, or an error
#   FETCH  its sources at PORT_LIBDATACHANNEL_COMMIT, built and linked in
#          statically with libjuice and usrsctp (git, a C++ compiler and
#          OpenSSL; -DOPENSSL_USE_STATIC_LIBS=TRUE for a package):
#          -DFETCHCONTENT_SOURCE_DIR_LIBDATACHANNEL=DIR has them already
#   OFF    none
set(PORT_NETPLAY AUTO CACHE STRING "the online match's transport (libdatachannel): AUTO, ON, FETCH or OFF")
set_property(CACHE PORT_NETPLAY PROPERTY STRINGS AUTO ON FETCH OFF)
if(NOT PORT_NETPLAY MATCHES "^(AUTO|ON|FETCH|OFF)$")
    message(FATAL_ERROR "PORT_NETPLAY is AUTO, ON, FETCH or OFF, not ${PORT_NETPLAY}")
endif()
# (v0.24.1; its submodules' commits are its own)
set(PORT_LIBDATACHANNEL_COMMIT a02b751917ac8afc8c58dc6f4461d25ff9465d48 CACHE STRING "PORT_NETPLAY=FETCH's libdatachannel")

if(PORT_NETPLAY STREQUAL "FETCH" AND NOT EMSCRIPTEN)
    enable_language(CXX)
endif()

function(port_transport target)
    if(PORT_NETPLAY STREQUAL "OFF")
        return()
    endif()
    if(EMSCRIPTEN)
        if(NOT PORT_WASM_TARGET STREQUAL "web")
            return() # (node has no WebRTC)
        endif()
        port_tsc(js net/web rtc_web)
        add_custom_target(port_rtc_web DEPENDS ${js})
        add_dependencies(${target} port_rtc_web)
        target_sources(${target} PRIVATE ${PORT}/net/web/rtc_web.c)
        target_include_directories(${target} PRIVATE ${PORT}/net/web)
        target_link_options(${target} PRIVATE --js-library=${js})
        set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS ${js})
        set(from "the browser's WebRTC")
    elseif(PORT_NETPLAY STREQUAL "FETCH")
        include(FetchContent)
        set(NO_MEDIA ON CACHE BOOL "" FORCE)
        set(NO_EXAMPLES ON CACHE BOOL "" FORCE)
        set(NO_TESTS ON CACHE BOOL "" FORCE)
        set(NO_WEBSOCKET OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(libdatachannel
            GIT_REPOSITORY https://github.com/paullouisageneau/libdatachannel.git
            GIT_TAG ${PORT_LIBDATACHANNEL_COMMIT}
            GIT_SUBMODULES deps/libjuice deps/usrsctp deps/plog
            EXCLUDE_FROM_ALL)
        FetchContent_MakeAvailable(libdatachannel)
        # (v0.24.1's configuration.cpp uses std::transform without <algorithm>)
        target_compile_options(datachannel-static PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-includealgorithm>)
        target_link_libraries(${target} PRIVATE datachannel-static)
        # (its C++ library: the program's own files are all C)
        set_target_properties(${target} PROPERTIES LINKER_LANGUAGE CXX)
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
            include(CheckLinkerFlag)
            check_linker_flag(CXX -static-libstdc++ PORT_STATIC_LIBSTDCXX)
            if(PORT_STATIC_LIBSTDCXX)
                target_link_options(${target} PRIVATE -static-libstdc++ -static-libgcc)
            endif()
        elseif(WIN32)
            target_link_libraries(${target} PRIVATE ws2_32 crypt32 bcrypt iphlpapi)
        endif()
        # the licences a package carries (NOTICES.md): BUILD/licenses (OpenSSL's
        # is the package's to add)
        foreach(lic libdatachannel:LICENSE libjuice:deps/libjuice/LICENSE usrsctp:deps/usrsctp/LICENSE.md
                plog:deps/plog/LICENSE)
            string(REPLACE ":" ";" lic ${lic})
            list(GET lic 0 name)
            list(GET lic 1 file)
            get_filename_component(ext ${file} EXT)
            configure_file(${libdatachannel_SOURCE_DIR}/${file} ${CMAKE_BINARY_DIR}/licenses/${name}-LICENSE${ext} COPYONLY)
        endforeach()
        set(from "libdatachannel, built here")
    else()
        find_package(LibDataChannel CONFIG QUIET)
        if(NOT TARGET LibDataChannel::LibDataChannel)
            if(PORT_NETPLAY STREQUAL "ON")
                message(FATAL_ERROR "PORT_NETPLAY=ON: no libdatachannel (its CMake package LibDataChannel); PORT_NETPLAY=FETCH builds it")
            endif()
            message(STATUS "online matches: no libdatachannel, so only --net-loopback (PORT_NETPLAY=FETCH builds it)")
            return()
        endif()
        target_link_libraries(${target} PRIVATE LibDataChannel::LibDataChannel)
        # the system's may be built with libnice, whose detach its destructor
        # gets wrong (net/nice_detach.c): the program's
        # nice_agent_attach_recv, exported, comes first
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
            target_compile_definitions(${target} PRIVATE PORT_NICE_DETACH_FIX)
            target_link_options(${target} PRIVATE -Wl,--export-dynamic-symbol=nice_agent_attach_recv)
            target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
        endif()
        set(from "the system's libdatachannel ${LibDataChannel_VERSION}")
    endif()
    target_compile_definitions(${target} PRIVATE PORT_HAVE_RTC)
    message(STATUS "online matches: ${from}")
endfunction()
