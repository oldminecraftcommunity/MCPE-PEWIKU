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
# Users include its headers as <raknet/BitStream.h>.
target_include_directories(raknet PUBLIC "${PROJECT_SOURCE_DIR}/third_party")
if(WIN32)
    target_compile_definitions(raknet PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(raknet PUBLIC ws2_32)
endif()

if(PEWIKU_UNITY_BUILD)
    set_target_properties(raknet PROPERTIES UNITY_BUILD ON)
    # A file-local name that a neighbour in the batch also uses.
    set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/UDPProxyCoordinator.cpp"
        PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON)
endif()
