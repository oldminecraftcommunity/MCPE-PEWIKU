cmake_minimum_required(VERSION 3.25)

project(pewiku LANGUAGES C CXX)

# MSVC: debug info goes into each .obj (/Z7) instead of one shared .pdb (/Zi). With /Zi every parallel cl
# writes to the same file through mspdbsrv and waits for it; the linker still makes the .pdb of the exe.
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(DEBUG)
    add_compile_definitions(DEBUG)
endif()

add_subdirectory(handheld/src)
