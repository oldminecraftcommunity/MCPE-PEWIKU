# miniupnpc 2.3.5 (https://github.com/miniupnp/miniupnp, BSD-3-Clause, see LICENSE): asks the router to open a
# port through UPnP IGD. Only the library sources; headers moved to include/miniupnpc as upstream installs them.
add_library(miniupnpc STATIC
    src/addr_is_reserved.c
    src/connecthostport.c
    src/igd_desc_parse.c
    src/minisoap.c
    src/minissdpc.c
    src/miniupnpc.c
    src/miniwget.c
    src/minixml.c
    src/portlistingparse.c
    src/receivedata.c
    src/upnpcommands.c
    src/upnpdev.c
    src/upnperrors.c
    src/upnpreplyparse.c
)

# Users include its headers as <miniupnpc/miniupnpc.h>
target_include_directories(miniupnpc SYSTEM PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_include_directories(miniupnpc PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include/miniupnpc" "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_definitions(miniupnpc PUBLIC MINIUPNP_STATICLIB)

set(PROJECT_VERSION 2.3.5)
configure_file(miniupnpcstrings.h.cmake "${CMAKE_CURRENT_BINARY_DIR}/miniupnpcstrings.h")

# The definitions are those of the upstream CMakeLists.txt
target_compile_options(miniupnpc PRIVATE $<IF:$<C_COMPILER_ID:MSVC>,/W0,-w>)
if(WIN32)
    target_compile_definitions(miniupnpc PRIVATE _WIN32_WINNT=0x0501 _CRT_SECURE_NO_WARNINGS _WINSOCK_DEPRECATED_NO_WARNINGS)
    target_link_libraries(miniupnpc PUBLIC ws2_32 iphlpapi)
else()
    target_compile_definitions(miniupnpc PRIVATE MINIUPNPC_SET_SOCKET_TIMEOUT MINIUPNPC_GET_SRC_ADDR _BSD_SOURCE _DEFAULT_SOURCE)
    if(APPLE)
        target_compile_definitions(miniupnpc PRIVATE _DARWIN_C_SOURCE)
    else()
        target_compile_definitions(miniupnpc PRIVATE _XOPEN_SOURCE=600)
    endif()
endif()
