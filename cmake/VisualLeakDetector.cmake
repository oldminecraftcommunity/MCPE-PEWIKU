# Visual Leak Detector (Windows, MSVC). When a Debug build exits, it reports every leaked block
# together with the call stack that allocated it. It is not part of the repository: install it from
# https://github.com/Azure/vld/releases, then configure with -DPEWIKU_VLD=ON.
# VLD_ROOT (a CMake or environment variable) points to a copy installed somewhere else.
#
# On Linux, leaks are found by AddressSanitizer (its LeakSanitizer part) instead.

option(PEWIKU_VLD "Report memory leaks with Visual Leak Detector in Debug builds (Windows)" OFF)

function(pewiku_use_vld target)
    if(NOT PEWIKU_VLD)
        return()
    endif()
    if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "PEWIKU_VLD needs an x64 build with MSVC")
    endif()
    if(PEWIKU_ASAN)
        message(FATAL_ERROR "PEWIKU_VLD and PEWIKU_ASAN cannot be on together: both intercept memory allocation")
    endif()

    set(program_files_x86 "ProgramFiles(x86)")
    find_path(VLD_ROOT include/vld.h
        HINTS
            "$ENV{VLD_ROOT}"
            "[HKEY_LOCAL_MACHINE\\SOFTWARE\\Visual Leak Detector;InstallPath]"
            "$ENV{ProgramFiles}/Visual Leak Detector"
            "$ENV{${program_files_x86}}/Visual Leak Detector"
        NO_DEFAULT_PATH
    )
    if(NOT VLD_ROOT OR NOT EXISTS "${VLD_ROOT}/bin/Win64/vld_x64.dll")
        message(FATAL_ERROR "Visual Leak Detector (x64) not found. Install it from "
            "https://github.com/Azure/vld/releases or set VLD_ROOT to its folder.")
    endif()
    message(STATUS "Visual Leak Detector: ${VLD_ROOT}")

    target_compile_definitions(${target} PRIVATE PEWIKU_VLD)
    target_include_directories(${target} PRIVATE "${VLD_ROOT}/include")
    # vld.h names its library itself (#pragma comment(lib, ...)), so the linker only needs the folder.
    target_link_directories(${target} PRIVATE "${VLD_ROOT}/lib/Win64")
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${VLD_ROOT}/bin/Win64/vld_x64.dll"
            "${VLD_ROOT}/bin/Win64/dbghelp.dll"
            "${VLD_ROOT}/bin/Win64/Microsoft.DTfW.DHL.manifest"
            "$<TARGET_FILE_DIR:${target}>"
    )
endfunction()
