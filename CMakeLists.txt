cmake_minimum_required(VERSION 3.16)

project(pewiku LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(DEBUG)
    add_compile_definitions(DEBUG)
endif()

add_subdirectory(handheld/src)
# The dedicated server does not build on Windows yet.
if(NOT WIN32)
    add_subdirectory(handheld/project/dedicated_server)
endif()
