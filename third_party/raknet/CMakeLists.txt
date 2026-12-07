# RakNet 4.036 (see RakNetVersion.h): one static library for the client and the server.
file(GLOB RAKNET_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
# Sources that this platform does not compile.
if(WIN32)
    list(REMOVE_ITEM RAKNET_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/Rackspace.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/VitaIncludes.cpp"
    )
else()
    list(REMOVE_ITEM RAKNET_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/VitaIncludes.cpp")
endif()

add_library(raknet STATIC ${RAKNET_SOURCES})
# Users include its headers as <raknet/BitStream.h>. SYSTEM: compilers do not warn about code in them.
target_include_directories(raknet SYSTEM PUBLIC "${PROJECT_SOURCE_DIR}/third_party")
# RakNet's flags do not follow the game's: Rand.cpp uses `register`, which C++17 removed, and we do not
# fix warnings in code we did not write.
set_target_properties(raknet PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_compile_options(raknet PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/W0,-w>)
if(WIN32)
    target_compile_definitions(raknet PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(raknet PUBLIC ws2_32)
endif()

if(PEWIKU_PCH)
    # The headers that most RakNet sources include. Through RakNetTypes.h they bring windows.h on Windows.
    target_precompile_headers(raknet PRIVATE
        <stdio.h>
        <stdlib.h>
        <string.h>
        "${CMAKE_CURRENT_SOURCE_DIR}/BitStream.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/GetTime.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/MessageIdentifiers.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/RakAssert.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/RakPeerInterface.h"
    )
endif()

if(PEWIKU_UNITY_BUILD)
    set_target_properties(raknet PROPERTIES UNITY_BUILD ON)
    # A file-local name that a neighbour in the batch also uses.
    set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/UDPProxyCoordinator.cpp"
        PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON)
endif()
