cmake_minimum_required(VERSION 3.25)

project(pewiku LANGUAGES C CXX)

# MSVC: debug info goes into each .obj (/Z7) instead of one shared .pdb (/Zi). With /Zi every parallel cl
# writes to the same file through mspdbsrv and waits for it; the linker still makes the .pdb of the exe.
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")

# Incremental linking can fail with LNK1235 when a static library with a precompiled header grows.
if(MSVC)
    add_link_options(/INCREMENTAL:NO)
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PEWIKU_PCH "Use precompiled headers (pch.h); turn off to check that every file includes what it uses" ON)
option(PEWIKU_UNITY_BUILD "Compile sources in batches of 8 (unity build): about 3x faster full builds" OFF)
option(PEWIKU_TESTS "Build the tests (pewiku_tests, run them with ctest)" ON)

if(DEBUG)
    add_compile_definitions(DEBUG)
endif()

include(cmake/Warnings.cmake)
include(cmake/Sanitizers.cmake)

add_subdirectory(third_party/raknet)
add_subdirectory(third_party/miniupnpc)
add_subdirectory(handheld/src)

if(PEWIKU_TESTS)
    enable_testing()
    add_subdirectory(third_party/doctest)
    add_subdirectory(tests)
endif()
