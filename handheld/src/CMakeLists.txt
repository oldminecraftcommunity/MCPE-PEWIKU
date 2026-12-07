option(LOCAL "Store desktop user data next to the executable" OFF)
option(PEWIKU_PCH "Use precompiled headers (pch.h); turn off to check that every file includes what it uses" ON)
option(PEWIKU_UNITY_BUILD "Compile sources in batches of 8 (unity build): about 3x faster full builds" OFF)

set(HANDHELD_DIR "${CMAKE_SOURCE_DIR}/handheld")
set(SRC_DIR "${HANDHELD_DIR}/src")

file(GLOB_RECURSE PEWIKU_SOURCES CONFIGURE_DEPENDS
    "${SRC_DIR}/*.c"
    "${SRC_DIR}/*.cpp"
)

# Sources that this platform does not compile.
if(WIN32)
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

# RakNet: the files from src/raknet that this platform compiles, as one library for the client and the server.
set(PEWIKU_RAKNET_SOURCES ${PEWIKU_SOURCES})
list(FILTER PEWIKU_RAKNET_SOURCES INCLUDE REGEX "/handheld/src/raknet/")
list(FILTER PEWIKU_SOURCES EXCLUDE REGEX "/handheld/src/raknet/")
add_library(raknet STATIC ${PEWIKU_RAKNET_SOURCES})
# Users include its headers as <raknet/BitStream.h>.
target_include_directories(raknet PUBLIC "${SRC_DIR}")
if(WIN32)
    target_compile_definitions(raknet PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(raknet PUBLIC ws2_32)
endif()

message(STATUS "Architecture: ${CMAKE_LIBRARY_ARCHITECTURE}")
# WIN32 makes a Windows GUI program (no console window); other platforms ignore it.
add_executable(pewiku WIN32 ${PEWIKU_SOURCES})

target_include_directories(pewiku PRIVATE "${SRC_DIR}")
target_link_libraries(pewiku PRIVATE raknet)

if(WIN32 OR (UNIX AND NOT APPLE AND NOT ANDROID))
    target_compile_definitions(pewiku PRIVATE PLATFORM_DESKTOP)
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

# The dedicated server: an executable without graphics and sound. STANDALONE_SERVER cuts the client parts
# out of the shared sources. Until the shared libraries (roadmap step 10) it keeps its own list of files.
set(PEWIKU_SERVER_SOURCES
    ${SRC_DIR}/main_dedicated.cpp
    ${SRC_DIR}/platform/input/Controller.cpp
    ${SRC_DIR}/platform/input/Keyboard.cpp
    ${SRC_DIR}/platform/input/Mouse.cpp
    ${SRC_DIR}/platform/input/Multitouch.cpp
    ${SRC_DIR}/platform/time.cpp
    ${SRC_DIR}/platform/CThread.cpp
    ${SRC_DIR}/NinecraftApp.cpp
    ${SRC_DIR}/Performance.cpp
    ${SRC_DIR}/SharedConstants.cpp
    ${SRC_DIR}/client/IConfigListener.cpp
    ${SRC_DIR}/client/Minecraft.cpp
    ${SRC_DIR}/client/Options.cpp
    ${SRC_DIR}/client/OptionsFile.cpp
    ${SRC_DIR}/client/OptionStrings.cpp
    ${SRC_DIR}/client/gamemode/GameMode.cpp
    ${SRC_DIR}/client/gamemode/CreativeMode.cpp
    ${SRC_DIR}/client/gamemode/SurvivalMode.cpp
    ${SRC_DIR}/client/player/LocalPlayer.cpp
    ${SRC_DIR}/client/player/RemotePlayer.cpp
    ${SRC_DIR}/client/player/input/KeyboardInput.cpp
    ${SRC_DIR}/locale/I18n.cpp
    ${SRC_DIR}/nbt/Tag.cpp
    ${SRC_DIR}/network/command/CommandServer.cpp
    ${SRC_DIR}/network/ClientSideNetworkHandler.cpp
    ${SRC_DIR}/network/NetEventCallback.cpp
    ${SRC_DIR}/network/Packet.cpp
    ${SRC_DIR}/network/RakNetInstance.cpp
    ${SRC_DIR}/network/ServerSideNetworkHandler.cpp
    ${SRC_DIR}/server/ArgumentsSettings.cpp
    ${SRC_DIR}/server/ServerLevel.cpp
    ${SRC_DIR}/server/ServerPlayer.cpp
    ${SRC_DIR}/util/DataIO.cpp
    ${SRC_DIR}/util/Mth.cpp
    ${SRC_DIR}/util/StringUtils.cpp
    ${SRC_DIR}/util/PerfTimer.cpp
    ${SRC_DIR}/util/Common.cpp
    ${SRC_DIR}/world/Direction.cpp
    ${SRC_DIR}/world/entity/AgableMob.cpp
    ${SRC_DIR}/world/entity/Entity.cpp
    ${SRC_DIR}/world/entity/EntityFactory.cpp
    ${SRC_DIR}/world/entity/FlyingMob.cpp
    ${SRC_DIR}/world/entity/HangingEntity.cpp
    ${SRC_DIR}/world/entity/Mob.cpp
    ${SRC_DIR}/world/entity/MobCategory.cpp
    ${SRC_DIR}/world/entity/Motive.cpp
    ${SRC_DIR}/world/entity/Painting.cpp
    ${SRC_DIR}/world/entity/PathfinderMob.cpp
    ${SRC_DIR}/world/entity/SynchedEntityData.cpp
    ${SRC_DIR}/world/entity/ai/control/MoveControl.cpp
    ${SRC_DIR}/world/entity/animal/Animal.cpp
    ${SRC_DIR}/world/entity/animal/Chicken.cpp
    ${SRC_DIR}/world/entity/animal/Cow.cpp
    ${SRC_DIR}/world/entity/animal/Pig.cpp
    ${SRC_DIR}/world/entity/animal/Sheep.cpp
    ${SRC_DIR}/world/entity/animal/WaterAnimal.cpp
    ${SRC_DIR}/world/entity/item/FallingTile.cpp
    ${SRC_DIR}/world/entity/item/ItemEntity.cpp
    ${SRC_DIR}/world/entity/item/PrimedTnt.cpp
    ${SRC_DIR}/world/entity/item/TripodCamera.cpp
    ${SRC_DIR}/world/entity/monster/Creeper.cpp
    ${SRC_DIR}/world/entity/monster/Monster.cpp
    ${SRC_DIR}/world/entity/monster/PigZombie.cpp
    ${SRC_DIR}/world/entity/monster/Skeleton.cpp
    ${SRC_DIR}/world/entity/monster/Spider.cpp
    ${SRC_DIR}/world/entity/monster/Zombie.cpp
    ${SRC_DIR}/world/entity/projectile/Arrow.cpp
    ${SRC_DIR}/world/entity/projectile/Throwable.cpp
    ${SRC_DIR}/world/entity/player/Inventory.cpp
    ${SRC_DIR}/world/entity/player/Player.cpp
    ${SRC_DIR}/world/food/SimpleFoodData.cpp
    ${SRC_DIR}/world/inventory/BaseContainerMenu.cpp
    ${SRC_DIR}/world/inventory/ContainerMenu.cpp
    ${SRC_DIR}/world/inventory/FillingContainer.cpp
    ${SRC_DIR}/world/inventory/FurnaceMenu.cpp
    ${SRC_DIR}/world/item/ArmorItem.cpp
    ${SRC_DIR}/world/item/BedItem.cpp
    ${SRC_DIR}/world/item/DyePowderItem.cpp
    ${SRC_DIR}/world/item/Item.cpp
    ${SRC_DIR}/world/item/ItemInstance.cpp
    ${SRC_DIR}/world/item/HangingEntityItem.cpp
    ${SRC_DIR}/world/item/HatchetItem.cpp
    ${SRC_DIR}/world/item/HoeItem.cpp
    ${SRC_DIR}/world/item/PickaxeItem.cpp
    ${SRC_DIR}/world/item/ShovelItem.cpp
    ${SRC_DIR}/world/item/crafting/ArmorRecipes.cpp
    ${SRC_DIR}/world/item/crafting/Recipe.cpp
    ${SRC_DIR}/world/item/crafting/Recipes.cpp
    ${SRC_DIR}/world/item/crafting/FurnaceRecipes.cpp
    ${SRC_DIR}/world/item/crafting/OreRecipes.cpp
    ${SRC_DIR}/world/item/crafting/StructureRecipes.cpp
    ${SRC_DIR}/world/item/crafting/ToolRecipes.cpp
    ${SRC_DIR}/world/item/crafting/WeaponRecipes.cpp
    ${SRC_DIR}/world/level/Explosion.cpp
    ${SRC_DIR}/world/level/Level.cpp
    ${SRC_DIR}/world/level/LightLayer.cpp
    ${SRC_DIR}/world/level/LightUpdate.cpp
    ${SRC_DIR}/world/level/MobSpawner.cpp
    ${SRC_DIR}/world/level/Region.cpp
    ${SRC_DIR}/world/level/TickNextTickData.cpp
    ${SRC_DIR}/world/level/biome/Biome.cpp
    ${SRC_DIR}/world/level/biome/BiomeSource.cpp
    ${SRC_DIR}/world/level/chunk/LevelChunk.cpp
    ${SRC_DIR}/world/level/dimension/Dimension.cpp
    ${SRC_DIR}/world/level/levelgen/CanyonFeature.cpp
    ${SRC_DIR}/world/level/levelgen/DungeonFeature.cpp
    ${SRC_DIR}/world/level/levelgen/LargeCaveFeature.cpp
    ${SRC_DIR}/world/level/levelgen/LargeFeature.cpp
    ${SRC_DIR}/world/level/levelgen/RandomLevelSource.cpp
    ${SRC_DIR}/world/level/levelgen/feature/Feature.cpp
    ${SRC_DIR}/world/level/levelgen/synth/ImprovedNoise.cpp
    ${SRC_DIR}/world/level/levelgen/synth/PerlinNoise.cpp
    ${SRC_DIR}/world/level/levelgen/synth/Synth.cpp
    ${SRC_DIR}/world/level/material/Material.cpp
    ${SRC_DIR}/world/level/pathfinder/Path.cpp
    ${SRC_DIR}/world/level/storage/ExternalFileLevelStorage.cpp
    ${SRC_DIR}/world/level/storage/ExternalFileLevelStorageSource.cpp
    ${SRC_DIR}/world/level/storage/FolderMethods.cpp
    ${SRC_DIR}/world/level/storage/LevelData.cpp
    ${SRC_DIR}/world/level/storage/LevelStorageSource.cpp
    ${SRC_DIR}/world/level/storage/RegionFile.cpp
    ${SRC_DIR}/world/level/tile/BedTile.cpp
    ${SRC_DIR}/world/level/tile/ChestTile.cpp
    ${SRC_DIR}/world/level/tile/CropTile.cpp
    ${SRC_DIR}/world/level/tile/DoorTile.cpp
    ${SRC_DIR}/world/level/tile/EntityTile.cpp
    ${SRC_DIR}/world/level/tile/FurnaceTile.cpp
    ${SRC_DIR}/world/level/tile/GrassTile.cpp
    ${SRC_DIR}/world/level/tile/HeavyTile.cpp
    ${SRC_DIR}/world/level/tile/LightGemTile.cpp
    ${SRC_DIR}/world/level/tile/MelonTile.cpp
    ${SRC_DIR}/world/level/tile/Mushroom.cpp
    ${SRC_DIR}/world/level/tile/NetherReactor.cpp
    ${SRC_DIR}/world/level/tile/NetherReactorPattern.cpp
    ${SRC_DIR}/world/level/tile/StairTile.cpp
    ${SRC_DIR}/world/level/tile/StemTile.cpp
    ${SRC_DIR}/world/level/tile/StoneSlabTile.cpp
    ${SRC_DIR}/world/level/tile/TallGrass.cpp
    ${SRC_DIR}/world/level/tile/Tile.cpp
    ${SRC_DIR}/world/level/tile/TrapDoorTile.cpp
    ${SRC_DIR}/world/level/tile/entity/ChestTileEntity.cpp
    ${SRC_DIR}/world/level/tile/entity/NetherReactorTileEntity.cpp
    ${SRC_DIR}/world/level/tile/entity/SignTileEntity.cpp
    ${SRC_DIR}/world/level/tile/entity/TileEntity.cpp
    ${SRC_DIR}/world/level/tile/entity/FurnaceTileEntity.cpp
    ${SRC_DIR}/world/phys/HitResult.cpp
)
add_executable(pewiku_server ${PEWIKU_SERVER_SOURCES})
target_compile_definitions(pewiku_server PRIVATE STANDALONE_SERVER)
find_package(Threads REQUIRED)
target_link_libraries(pewiku_server PRIVATE raknet Threads::Threads)

if(WIN32)
    target_compile_definitions(pewiku_server PRIVATE _CRT_SECURE_NO_WARNINGS)
    if(MSVC)
        target_compile_options(pewiku_server PRIVATE /W3)
    endif()
    pewiku_copy_msvc_runtime(pewiku_server)
endif()

if(PEWIKU_PCH)
    # Each target builds its own: a precompiled header is only valid with the same flags and defines.
    foreach(target raknet pewiku pewiku_server)
        target_precompile_headers(${target} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:${SRC_DIR}/pch.h>")
    endforeach()
endif()

if(PEWIKU_UNITY_BUILD)
    # CMake glues the sources of each target into files of 8 and compiles those. Files in one batch share
    # one translation unit: a static function or a global constant with the same name in two of them, or
    # a `using namespace` in one of them, breaks the batch. The files below do that and stay on their own.
    set_target_properties(raknet pewiku pewiku_server PROPERTIES UNITY_BUILD ON)
    set_source_files_properties(
        # File-local constants and functions with names that a neighbour also uses.
        "${SRC_DIR}/client/gamemode/CreatorMode.cpp"
        "${SRC_DIR}/client/gui/screens/ChestScreen.cpp"
        "${SRC_DIR}/client/gui/screens/FurnaceScreen.cpp"
        "${SRC_DIR}/client/gui/screens/InBedScreen.cpp"
        "${SRC_DIR}/client/gui/screens/SelectWorldScreen.cpp"
        "${SRC_DIR}/client/gui/screens/SimpleChooseLevelScreen.cpp"
        "${SRC_DIR}/platform/audio/SoundSystemWin32.cpp"
        "${SRC_DIR}/raknet/UDPProxyCoordinator.cpp"
        "${SRC_DIR}/world/item/crafting/ToolRecipes.cpp"
        "${SRC_DIR}/world/item/crafting/WeaponRecipes.cpp"
        # A CategoryButton class of its own, next to the shared one in client/gui/components.
        "${SRC_DIR}/client/gui/screens/crafting/PaneCraftingScreen.cpp"
        # `using namespace RakNet`: RakNet::Packet would clash with the game's Packet in the batch.
        "${SRC_DIR}/network/NATPunchHandler.cpp"
        "${SRC_DIR}/network/PHPDirectoryServer2.cpp"
        PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON)
endif()
