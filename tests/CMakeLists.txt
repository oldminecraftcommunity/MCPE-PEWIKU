add_executable(pewiku_tests
    main.cpp
    AnimalTest.cpp
    ArrowTest.cpp
    BabyMobTest.cpp
    CameraTest.cpp
    ChatTest.cpp
    ChestTest.cpp
    CommandTextTest.cpp
    CraftingOrderTest.cpp
    CreativeItemsTest.cpp
    Damage.cpp
    DataLayerTest.cpp
    DefaultOptionsTest.cpp
    DifficultyTest.cpp
    DoorTest.cpp
    DragScrollTest.cpp
    EntitiesDatTest.cpp
    EntityLightTest.cpp
    EntityWaterTest.cpp
    ExplosionTest.cpp
    FallingTileTest.cpp
    FigurePoseTest.cpp
    FillingContainerTest.cpp
    FireTest.cpp
    FontGlyphsTest.cpp
    Golden.cpp
    GroundBlendTest.cpp
    GuestTest.cpp
    HeldItemModelsTest.cpp
    HeldLightTest.cpp
    GuiLayoutTest.cpp
    GuiScaleTest.cpp
    LevelDatTest.cpp
    LevelEntitiesTest.cpp
    MobArena.cpp
    MobCombatTest.cpp
    MobGearTest.cpp
    MobMovementTest.cpp
    MobPathTest.cpp
    MobRidingTest.cpp
    MobSaveTest.cpp
    MobSpawnerTest.cpp
    MouseBuildInputTest.cpp
    MthTest.cpp
    LocalizationTest.cpp
    OptionsTest.cpp
    PacketTest.cpp
    PasswordEntryTest.cpp
    PlayerLookTest.cpp
    PlayerStepAsideTest.cpp
    LightColorsTest.cpp
    LightTest.cpp
    LoadingScreenTest.cpp
    SideLightTest.cpp
    SidePatternTest.cpp
    SkyTest.cpp
    StickMotionTest.cpp
    StringUtilsTest.cpp
    SurfaceTest.cpp
    ThemeLayoutTest.cpp
    NbtTest.cpp
    MovementBufferTest.cpp
    NearChunksTest.cpp
    NetherReactorTest.cpp
    NodeTableTest.cpp
    PortForwardingTest.cpp
    RandomTest.cpp
    RakNetWindowTest.cpp
    RebuildQueueTest.cpp
    RecipesGoldenTest.cpp
    RefusedUseTest.cpp
    RegionFileTest.cpp
    RenderRegionTest.cpp
    ServerFilesTest.cpp
    ServerSettingsTest.cpp
    TestWorld.cpp
    TilesGoldenTest.cpp
    TorchTest.cpp
    TouchControlsTest.cpp
    UnknownItemTest.cpp
    WindowStateTest.cpp
    WorldAccessTest.cpp
    WorldGenTest.cpp
    WorldNoticeTest.cpp
    WorldListTest.cpp
    WorldPacketsTest.cpp
    WorldPagesTest.cpp
    WorldRulesTest.cpp
    WorldSaveTest.cpp
    # pewiku_common calls Inventory (LeafTile, Player), and each program compiles its own copy of it.
    "${PROJECT_SOURCE_DIR}/handheld/src/world/entity/player/Inventory.cpp"
    # Only the client has these.
    "${PROJECT_SOURCE_DIR}/handheld/src/client/gui/components/DragScroll.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/gui/hud/StickMotion.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/gui/hud/TouchControlsLayout.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/player/input/touchscreen/TouchControls.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/HeldItemModels.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/HeldLight.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/LightColors.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/RenderRegion.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/SideLight.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/culling/Frustum.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/SurfaceTint.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/surface/ColdMap.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/surface/GroundBlend.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/surface/SidePattern.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/surface/SidePicture.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/surface/TerrainAtlas.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/surface/TileCopies.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/surface/TileMargins.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/surface/TileSprite.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/sky/CloudPattern.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/sky/CloudShadeMap.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/sky/SkyColors.cpp"
    # Only the dedicated server has these.
    "${PROJECT_SOURCE_DIR}/handheld/src/server/ArgumentsSettings.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/server/GameRulesFile.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/server/PropertiesFile.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/server/ServerFiles.cpp"
    "${PROJECT_SOURCE_DIR}/handheld/src/server/ServerSettings.cpp"
)
target_link_libraries(pewiku_tests PRIVATE pewiku_common doctest)
target_compile_definitions(pewiku_tests PRIVATE PEWIKU_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data")

# The pictures of the client, on a machine that can build it
find_package(PNG QUIET)
if(PNG_FOUND)
    target_sources(pewiku_tests PRIVATE InterfacePicturesTest.cpp)
    target_link_libraries(pewiku_tests PRIVATE PNG::PNG)
    target_compile_definitions(pewiku_tests PRIVATE PEWIKU_IMAGES="${PROJECT_SOURCE_DIR}/handheld/data/images")
endif()
# The sides of the blocks. The headers of the renderer need OpenGL, nothing is drawn.
find_package(GLEW QUIET)
find_package(OpenGL QUIET)
if(GLEW_FOUND AND OPENGL_FOUND)
    target_sources(pewiku_tests PRIVATE
        TileRendererTest.cpp
        VertexRecorder.cpp
        "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/TileRenderer.cpp"
        "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/surface/SidePainter.cpp"
        "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/surface/SideVertex.cpp"
        "${PROJECT_SOURCE_DIR}/handheld/src/client/renderer/surface/SurfacePainter.cpp"
    )
    target_link_libraries(pewiku_tests PRIVATE GLEW::GLEW OpenGL::GL)
endif()
pewiku_set_warnings(pewiku_tests)
if(WIN32)
    target_compile_definitions(pewiku_tests PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()
if(MSVC)
    # Some tests have Russian text in their sources
    target_compile_options(pewiku_tests PRIVATE /utf-8)
endif()

if(PEWIKU_PCH)
    target_precompile_headers(pewiku_tests PRIVATE "${PROJECT_SOURCE_DIR}/handheld/src/pch.h" <doctest/doctest.h>)
    # It asks doctest.h for the implementation, and the precompiled one is without it.
    set_source_files_properties(main.cpp PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
endif()

add_test(NAME pewiku_tests COMMAND pewiku_tests)
# glibc fills new memory with 0x7f: a member without a value becomes a huge number
set_tests_properties(pewiku_tests PROPERTIES ENVIRONMENT "MALLOC_PERTURB_=128")
