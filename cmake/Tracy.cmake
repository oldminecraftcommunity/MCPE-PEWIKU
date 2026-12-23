# Tracy (https://github.com/wolfpld/tracy) shows where the time of a frame goes. The zones are marked in the
# code with PROFILE_ZONE from util/Profiler.h. Configure a Release build with -DPEWIKU_TRACY=ON, start the
# game and connect tracy-profiler from the Tracy release of the same version.
# Players do not get it: without the option the macros are empty and nothing is downloaded.

option(PEWIKU_TRACY "Measure the game with the Tracy profiler (downloads its sources)" OFF)

function(pewiku_use_tracy target)
    if(NOT PEWIKU_TRACY)
        return()
    endif()

    include(FetchContent)
    set(TRACY_ENABLE ON)
    # Record only while the profiler is connected, and let only this computer connect
    set(TRACY_ON_DEMAND ON)
    set(TRACY_ONLY_LOCALHOST ON)
    set(TRACY_NO_BROADCAST ON)
    FetchContent_Declare(tracy
        URL https://github.com/wolfpld/tracy/archive/refs/tags/v0.15.1.tar.gz
        URL_HASH SHA256=a76f40ad734dcbf1f0fcb9b010b20be7aa61799ccd1f0cfd9204d741055625a4
        SYSTEM
    )
    FetchContent_MakeAvailable(tracy)
    target_link_libraries(${target} PUBLIC Tracy::TracyClient)
endfunction()
