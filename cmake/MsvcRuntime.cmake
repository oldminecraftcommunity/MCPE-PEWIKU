# Visual C++ runtime next to the exe. A player's PC may have no Visual C++ Redistributable installed, and then
# a Release exe stops with "MSVCP140.dll was not found". Microsoft allows copying the Release runtime DLLs next
# to the program ("app-local" deployment), so Release builds get them. The DLLs of the libraries (glew, libpng,
# zlib) are copied by vcpkg.
#
# Debug builds are left alone: they use the debug runtime (MSVCP140D.dll and others), which only Visual Studio
# installs and which may not be redistributed. Players get Release builds.
# The Universal CRT (ucrtbase.dll) is part of Windows 10 and later, so it is not copied.

# The targets must share one output folder. The DLLs are copied once, before any of them links: after linking,
# vcpkg opens the DLLs next to the exe, and fails if another target is writing them.
function(pewiku_copy_msvc_runtime target)
    if(NOT MSVC)
        return()
    endif()

    # The standard module finds the DLLs of the current compiler in Visual Studio's VC\Redist folder.
    # With SKIP it only fills CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS and adds no install() rules.
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_SKIP TRUE)
    include(InstallRequiredSystemLibraries)
    if(NOT CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS)
        message(FATAL_ERROR "Visual C++ runtime DLLs not found in Visual Studio's VC\\Redist folder")
    endif()

    # CMake evaluates generator expressions per build configuration when it writes the build files:
    # in Debug the whole command expands to nothing.
    add_custom_command(OUTPUT msvc_runtime.stamp
        COMMAND "$<$<NOT:$<CONFIG:Debug>>:${CMAKE_COMMAND};-E;copy_if_different;${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS};$<TARGET_FILE_DIR:${target}>>"
        COMMAND "${CMAKE_COMMAND}" -E touch msvc_runtime.stamp
        DEPENDS ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS}
        COMMAND_EXPAND_LISTS
        VERBATIM
    )
    add_custom_target(pewiku_msvc_runtime DEPENDS msvc_runtime.stamp)
    foreach(dependent ${target} ${ARGN})
        add_dependencies(${dependent} pewiku_msvc_runtime)
    endforeach()
endfunction()
