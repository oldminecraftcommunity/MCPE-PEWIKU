# The Android client: a library that Gradle packs into the APK with the data of the game (android/app).
# Dependencies come from the Android packages of Gradle, libpng from its sources; zlib is in the NDK.
find_package(game-activity REQUIRED CONFIG)
find_package(oboe REQUIRED CONFIG)

include(FetchContent)
set(PNG_SHARED OFF CACHE BOOL "" FORCE)
set(PNG_TESTS OFF CACHE BOOL "" FORCE)
set(PNG_TOOLS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(libpng
    URL https://codeload.github.com/pnggroup/libpng/tar.gz/refs/tags/v1.6.59
    URL_HASH SHA256=2540302a1844ad2b2b501977abecfa850f265f97b78f065a712ab4074a89f5b5
)
FetchContent_MakeAvailable(libpng)

add_library(pewiku SHARED ${PEWIKU_CLIENT_SOURCES})
target_link_libraries(pewiku PRIVATE
    pewiku_common
    game-activity::game-activity_static
    oboe::oboe
    png_static
    android
    log
    EGL
    GLESv3
)
# Only Java calls this function, the linker would drop it.
target_link_options(pewiku PRIVATE "-Wl,-u,Java_com_google_androidgamesdk_GameActivity_initializeNativeCode")
pewiku_set_warnings(pewiku)

if(PEWIKU_PCH)
    foreach(target pewiku_common pewiku)
        target_precompile_headers(${target} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:${SRC_DIR}/pch.h>")
    endforeach()
endif()
if(PEWIKU_UNITY_BUILD)
    set_target_properties(pewiku_common pewiku PROPERTIES UNITY_BUILD ON)
endif()
