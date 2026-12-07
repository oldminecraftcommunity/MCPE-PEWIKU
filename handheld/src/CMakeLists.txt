option(LOCAL "Store desktop user data next to the executable" OFF)

set(HANDHELD_DIR "${CMAKE_SOURCE_DIR}/handheld")
set(SRC_DIR "${HANDHELD_DIR}/src")

file(GLOB_RECURSE PEWIKU_SOURCES CONFIGURE_DEPENDS
    "${SRC_DIR}/*.c"
    "${SRC_DIR}/*.cpp"
)

if(WIN32)
    # The same files as handheld/project/win32/MinecraftWin32.vcxproj compiles.
    set(PEWIKU_EXCLUDED_SOURCES
        "${SRC_DIR}/AppPlatform_unix.cpp"
        "${SRC_DIR}/main_android.cpp"
        "${SRC_DIR}/main_dedicated.cpp"
        "${SRC_DIR}/platform/audio/SoundSystemSL.cpp"
        "${SRC_DIR}/raknet/Rackspace.cpp"
        "${SRC_DIR}/raknet/VitaIncludes.cpp"
        "${SRC_DIR}/server/ArgumentsSettings.cpp"
        "${SRC_DIR}/server/CreatorLevel.cpp"
        "${SRC_DIR}/world/Difficulty.cpp"
        "${SRC_DIR}/world/level/tile/SandTile.cpp"
    )
else()
    set(PEWIKU_EXCLUDED_SOURCES
        "${SRC_DIR}/AppPlatform_win32.cpp"
        "${SRC_DIR}/main_android.cpp"
        "${SRC_DIR}/main_dedicated.cpp"
        "${SRC_DIR}/platform/audio/SoundSystemSL.cpp"
        "${SRC_DIR}/world/level/tile/SandTile.cpp"
        "${SRC_DIR}/raknet/RakNetSocket2_Windows_Linux_360.cpp"
        "${SRC_DIR}/raknet/RakNetSocket2_360_720.cpp"
        "${SRC_DIR}/raknet/RakNetSocket2_PS3_PS4.cpp"
        "${SRC_DIR}/raknet/RakNetSocket2_PS4.cpp"
        "${SRC_DIR}/raknet/RakNetSocket2_Vita.cpp"
        "${SRC_DIR}/raknet/RakNetSocket2_WindowsStore8.cpp"
        "${SRC_DIR}/raknet/VitaIncludes.cpp"
        "${SRC_DIR}/raknet/PS4Includes.cpp"
    )
endif()
list(REMOVE_ITEM PEWIKU_SOURCES ${PEWIKU_EXCLUDED_SOURCES})

message(STATUS "Architecture: ${CMAKE_LIBRARY_ARCHITECTURE}")
# WIN32 makes a Windows GUI program (no console window); other platforms ignore it.
add_executable(pewiku WIN32 ${PEWIKU_SOURCES})

target_include_directories(pewiku PRIVATE
    "${SRC_DIR}"
    "${SRC_DIR}/raknet"
)

if(WIN32 OR (UNIX AND NOT APPLE AND NOT ANDROID))
    add_compile_definitions(PLATFORM_DESKTOP)
endif()
if(WIN32)
    target_compile_definitions(pewiku PRIVATE
        _CRT_SECURE_NO_WARNINGS
        $<$<CONFIG:Debug>:DEBUG>
        $<$<CONFIG:Debug>:GLDEBUG>
    )
else()
    target_compile_definitions(pewiku PRIVATE NO_EGL USE_VBO)
endif()
if(LOCAL)
    target_compile_definitions(pewiku PRIVATE LOCAL)
endif()

if(WIN32)
    # On Windows these come from vcpkg, see vcpkg.json in the repository root.
    find_package(PNG REQUIRED)
    find_package(GLEW REQUIRED)
    find_package(OpenGL REQUIRED)

    if(MSVC)
        target_compile_options(pewiku PRIVATE /W3)
        # The program starts in main(), not WinMain().
        target_link_options(pewiku PRIVATE /ENTRY:mainCRTStartup)
    endif()
    target_link_libraries(pewiku PRIVATE
        PNG::PNG
        GLEW::GLEW
        OpenGL::GL
        ws2_32
    )

    add_custom_command(TARGET pewiku POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${HANDHELD_DIR}/data" "$<TARGET_FILE_DIR:pewiku>/data"
    )

    # Optional leak reports, off by default: see cmake/VisualLeakDetector.cmake.
    include("${CMAKE_SOURCE_DIR}/cmake/VisualLeakDetector.cmake")
    pewiku_use_vld(pewiku)

    # Release builds get the Visual C++ runtime DLLs next to the exe: see cmake/MsvcRuntime.cmake.
    include("${CMAKE_SOURCE_DIR}/cmake/MsvcRuntime.cmake")
    pewiku_copy_msvc_runtime(pewiku)
else()
    find_package(Threads REQUIRED)
    find_package(PNG REQUIRED)
    find_package(GLEW REQUIRED)
    find_package(SDL2 REQUIRED)
    find_package(OpenAL REQUIRED)
    find_package(OpenGL REQUIRED)

    target_link_libraries(pewiku PRIVATE
        Threads::Threads
        PNG::PNG
        GLEW::GLEW
        SDL2::SDL2
        OpenAL::OpenAL
        OpenGL::GL
        dl
        m
    )

    add_custom_command(TARGET pewiku POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "$<TARGET_FILE_DIR:pewiku>/data"
        COMMAND "${CMAKE_COMMAND}" -E create_symlink "${HANDHELD_DIR}/data" "$<TARGET_FILE_DIR:pewiku>/data"
    )
endif()
