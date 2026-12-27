option(LOCAL "Store desktop user data next to the executable" OFF)

set(HANDHELD_DIR "${CMAKE_SOURCE_DIR}/handheld")
set(SRC_DIR "${HANDHELD_DIR}/src")

file(GLOB_RECURSE PEWIKU_SOURCES CONFIGURE_DEPENDS
    "${SRC_DIR}/*.c"
    "${SRC_DIR}/*.cpp"
)

# Sources that this platform does not compile.
if(ANDROID)
    set(PEWIKU_EXCLUDED_SOURCES
        "${SRC_DIR}/AppPlatform_unix.cpp"
        "${SRC_DIR}/AppPlatform_win32.cpp"
        "${SRC_DIR}/main.cpp"
        "${SRC_DIR}/platform/audio/SoundSystemAL.cpp"
        "${SRC_DIR}/platform/audio/SoundSystemWin32.cpp"
    )
elseif(WIN32)
    set(PEWIKU_EXCLUDED_SOURCES
        "${SRC_DIR}/AppPlatform_unix.cpp"
    )
else()
    set(PEWIKU_EXCLUDED_SOURCES
        "${SRC_DIR}/AppPlatform_win32.cpp"
    )
endif()
if(NOT ANDROID)
    list(APPEND PEWIKU_EXCLUDED_SOURCES
        "${SRC_DIR}/client/renderer/FixedFunction.cpp"
        "${SRC_DIR}/platform/android/AndroidInput.cpp"
        "${SRC_DIR}/platform/android/AndroidPlatform.cpp"
        "${SRC_DIR}/platform/android/EglWindow.cpp"
        "${SRC_DIR}/platform/android/main_android.cpp"
        "${SRC_DIR}/platform/audio/SoundSystemOboe.cpp"
    )
endif()
list(REMOVE_ITEM PEWIKU_SOURCES ${PEWIKU_EXCLUDED_SOURCES})

find_package(Threads REQUIRED)

# Code that the client and the dedicated server share, compiled once. A file belongs here only if neither
# it nor the headers it includes test STANDALONE_SERVER or the client's defines (PLATFORM_DESKTOP, DEBUG,
# GLDEBUG, LOCAL): this library is compiled without them.
file(GLOB_RECURSE PEWIKU_COMMON_SOURCES CONFIGURE_DEPENDS
    "${SRC_DIR}/locale/*.cpp"
    "${SRC_DIR}/nbt/*.cpp"
    "${SRC_DIR}/util/*.cpp"
    "${SRC_DIR}/world/*.cpp"
)
list(REMOVE_ITEM PEWIKU_COMMON_SOURCES
    ${PEWIKU_EXCLUDED_SOURCES}
    # Inventory.cpp tests DEBUG, ExternalFileLevelStorageSource.cpp STANDALONE_SERVER.
    "${SRC_DIR}/world/entity/player/Inventory.cpp"
    "${SRC_DIR}/world/level/storage/ExternalFileLevelStorageSource.cpp"
)
list(APPEND PEWIKU_COMMON_SOURCES
    "${SRC_DIR}/SharedConstants.cpp"
    "${SRC_DIR}/client/ClientId.cpp"
    "${SRC_DIR}/client/OptionsFile.cpp"
    "${SRC_DIR}/client/OptionsStorage.cpp"
    "${SRC_DIR}/client/PlayerName.cpp"
    "${SRC_DIR}/client/gui/state/Chat.cpp"
    "${SRC_DIR}/client/gui/state/SentMessages.cpp"
    "${SRC_DIR}/client/multiplayer/GuestWorld.cpp"
    "${SRC_DIR}/client/player/InventoryMirror.cpp"
    "${SRC_DIR}/client/player/RemotePlayer.cpp"
    "${SRC_DIR}/network/ChatText.cpp"
    "${SRC_DIR}/network/DisconnectReason.cpp"
    "${SRC_DIR}/network/ExternalServerFile.cpp"
    "${SRC_DIR}/network/NetEventCallback.cpp"
    "${SRC_DIR}/network/Packet.cpp"
    "${SRC_DIR}/network/GuestFeatures.cpp"
    "${SRC_DIR}/network/PortForwarding.cpp"
    "${SRC_DIR}/network/RakNetInstance.cpp"
    "${SRC_DIR}/network/RefusedUse.cpp"
    "${SRC_DIR}/network/UpnpRouter.cpp"
    "${SRC_DIR}/network/command/CommandText.cpp"
    "${SRC_DIR}/network/packet/WorldInfoPacket.cpp"
    "${SRC_DIR}/network/password/PasswordMark.cpp"
    "${SRC_DIR}/network/password/PasswordPrompt.cpp"
    "${SRC_DIR}/platform/CThread.cpp"
    "${SRC_DIR}/platform/LockedFile.cpp"
    "${SRC_DIR}/platform/input/Keyboard.cpp"
    "${SRC_DIR}/platform/input/Mouse.cpp"
    "${SRC_DIR}/platform/input/Multitouch.cpp"
    "${SRC_DIR}/platform/log.cpp"
    "${SRC_DIR}/platform/time.cpp"
    "${SRC_DIR}/server/DeathMessage.cpp"
    "${SRC_DIR}/server/HostWorld.cpp"
    "${SRC_DIR}/server/ServerLevel.cpp"
    "${SRC_DIR}/server/access/BanList.cpp"
    "${SRC_DIR}/server/access/EntryCheck.cpp"
    "${SRC_DIR}/server/access/OperatorList.cpp"
    "${SRC_DIR}/server/access/PasswordBook.cpp"
)
add_library(pewiku_common STATIC ${PEWIKU_COMMON_SOURCES})
target_include_directories(pewiku_common PUBLIC "${SRC_DIR}")
# Headers of the library include RakNet's (LevelData.h, RegionFile.h) and pthread.h (CThread.h).
target_link_libraries(pewiku_common PUBLIC raknet Threads::Threads PRIVATE miniupnpc)
pewiku_set_warnings(pewiku_common)
include("${PROJECT_SOURCE_DIR}/cmake/Tracy.cmake")
pewiku_use_tracy(pewiku_common)
if(WIN32)
    target_compile_definitions(pewiku_common PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# Only the dedicated server compiles these.
set(PEWIKU_SERVER_ONLY_SOURCES
    "${SRC_DIR}/main_dedicated.cpp"
    "${SRC_DIR}/server/ArgumentsSettings.cpp"
    "${SRC_DIR}/server/GameRulesFile.cpp"
    "${SRC_DIR}/server/PropertiesFile.cpp"
    "${SRC_DIR}/server/ServerFiles.cpp"
    "${SRC_DIR}/server/ServerPlatform.cpp"
    "${SRC_DIR}/server/ServerSettings.cpp"
)
# Shared sources that STANDALONE_SERVER or the client's defines change: each executable compiles its own copy.
set(PEWIKU_SERVER_VARIANT_SOURCES
    "${SRC_DIR}/NinecraftApp.cpp"
    "${SRC_DIR}/client/IConfigListener.cpp"
    "${SRC_DIR}/client/Minecraft.cpp"
    "${SRC_DIR}/client/Options.cpp"
    "${SRC_DIR}/client/gamemode/CreativeMode.cpp"
    "${SRC_DIR}/client/gamemode/GameMode.cpp"
    "${SRC_DIR}/client/gamemode/SurvivalMode.cpp"
    "${SRC_DIR}/client/player/LocalPlayer.cpp"
    "${SRC_DIR}/client/player/input/KeyboardInput.cpp"
    "${SRC_DIR}/network/ClientSideNetworkHandler.cpp"
    "${SRC_DIR}/network/ServerSideNetworkHandler.cpp"
    "${SRC_DIR}/network/command/CommandServer.cpp"
    "${SRC_DIR}/server/ServerPlayer.cpp"
    "${SRC_DIR}/world/entity/player/Inventory.cpp"
    "${SRC_DIR}/world/level/storage/ExternalFileLevelStorageSource.cpp"
)

# The client: every source of this platform except the library and the server's own files.
set(PEWIKU_CLIENT_SOURCES ${PEWIKU_SOURCES})
list(REMOVE_ITEM PEWIKU_CLIENT_SOURCES ${PEWIKU_COMMON_SOURCES} ${PEWIKU_SERVER_ONLY_SOURCES})

# With PEWIKU_UNITY_BUILD CMake glues the sources of each target into files of 8 and compiles those. Files in
# one batch share one translation unit: a static function or a global constant with the same name in two of
# them, or a `using namespace` in one of them, breaks the batch. These files do that and stay on their own.
set_source_files_properties(
    # File-local constants and functions with names that a neighbour also uses.
    "${SRC_DIR}/client/gui/components/buttons/ChoiceButton.cpp"
    "${SRC_DIR}/client/gui/hud/PlayerStatus.cpp"
    "${SRC_DIR}/client/gui/screens/InBedScreen.cpp"
    "${SRC_DIR}/client/gui/screens/inventory/NameTag.cpp"
    "${SRC_DIR}/platform/audio/SoundSystemWin32.cpp"
    "${SRC_DIR}/world/item/crafting/ToolRecipes.cpp"
    "${SRC_DIR}/world/item/crafting/WeaponRecipes.cpp"
    # Turns off the macros of its header.
    "${SRC_DIR}/client/renderer/FixedFunction.cpp"
    PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON)

if(ANDROID)
    include("${PROJECT_SOURCE_DIR}/cmake/Android.cmake")
    return()
endif()

# The data folder next to the executables. The dedicated server reads only the languages.
if(WIN32)
    file(GLOB_RECURSE PEWIKU_DATA CONFIGURE_DEPENDS "${HANDHELD_DIR}/data/*")
    # A new file can be older than the last copy, so the list of files counts too.
    set(PEWIKU_DATA_LIST "${CMAKE_CURRENT_BINARY_DIR}/data-files.txt")
    file(GENERATE OUTPUT "${PEWIKU_DATA_LIST}" CONTENT "${PEWIKU_DATA}")
    add_custom_command(OUTPUT data.stamp
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${HANDHELD_DIR}/data" "$<TARGET_FILE_DIR:pewiku>/data"
        COMMAND "${CMAKE_COMMAND}" -E touch data.stamp
        DEPENDS ${PEWIKU_DATA} "${PEWIKU_DATA_LIST}"
    )
else()
    add_custom_command(OUTPUT data.stamp
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "$<TARGET_FILE_DIR:pewiku>/data"
        COMMAND "${CMAKE_COMMAND}" -E create_symlink "${HANDHELD_DIR}/data" "$<TARGET_FILE_DIR:pewiku>/data"
        COMMAND "${CMAKE_COMMAND}" -E touch data.stamp
    )
endif()
add_custom_target(pewiku_data DEPENDS data.stamp)

message(STATUS "Architecture: ${CMAKE_LIBRARY_ARCHITECTURE}")
# WIN32 makes a Windows GUI program (no console window); other platforms ignore it.
add_executable(pewiku WIN32 ${PEWIKU_CLIENT_SOURCES})

target_link_libraries(pewiku PRIVATE pewiku_common raknet)
add_dependencies(pewiku pewiku_data)
pewiku_set_warnings(pewiku)

if(NOT ANDROID)
    target_compile_definitions(pewiku PRIVATE PLATFORM_DESKTOP)
endif()
if(WIN32)
    target_compile_definitions(pewiku PRIVATE
        _CRT_SECURE_NO_WARNINGS
        $<$<CONFIG:Debug>:DEBUG>
        $<$<CONFIG:Debug>:GLDEBUG>
    )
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
        # The program starts in main(), not WinMain().
        target_link_options(pewiku PRIVATE /ENTRY:mainCRTStartup)
    endif()
    target_link_libraries(pewiku PRIVATE
        PNG::PNG
        GLEW::GLEW
        OpenGL::GL
        ws2_32
    )

    # Optional leak reports, off by default: see cmake/VisualLeakDetector.cmake.
    include("${CMAKE_SOURCE_DIR}/cmake/VisualLeakDetector.cmake")
    pewiku_use_vld(pewiku)
else()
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
endif()

# The dedicated server: an executable without graphics and sound. STANDALONE_SERVER cuts the client parts
# out of its copy of the variant sources.
add_executable(pewiku_server ${PEWIKU_SERVER_ONLY_SOURCES} ${PEWIKU_SERVER_VARIANT_SOURCES})
target_compile_definitions(pewiku_server PRIVATE STANDALONE_SERVER)
target_link_libraries(pewiku_server PRIVATE pewiku_common raknet Threads::Threads)
add_dependencies(pewiku_server pewiku_data)
pewiku_set_warnings(pewiku_server)
if(PEWIKU_UBSAN)
    # The server's copy of NinecraftApp.cpp calls methods of Screen, a client class that the server does not
    # link, and UBSan's vptr check needs the type info of that class.
    target_compile_options(pewiku_server PRIVATE -fno-sanitize=vptr)
endif()

if(WIN32)
    target_compile_definitions(pewiku_server PRIVATE _CRT_SECURE_NO_WARNINGS)

    # Release builds get the Visual C++ runtime DLLs next to the exe: see cmake/MsvcRuntime.cmake.
    include("${CMAKE_SOURCE_DIR}/cmake/MsvcRuntime.cmake")
    pewiku_copy_msvc_runtime(pewiku pewiku_server)
    pewiku_copy_asan_runtime(pewiku pewiku_server)
endif()

if(PEWIKU_PCH)
    # Each target builds its own: a precompiled header is only valid with the same flags and defines.
    foreach(target pewiku_common pewiku pewiku_server)
        target_precompile_headers(${target} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:${SRC_DIR}/pch.h>")
    endforeach()
    # client/renderer/gles.h brings it to most files of the client.
    target_precompile_headers(pewiku PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:<GL/glew.h$<ANGLE-R>>")
endif()

if(PEWIKU_UNITY_BUILD)
    set_target_properties(pewiku_common pewiku pewiku_server PROPERTIES UNITY_BUILD ON)
endif()
