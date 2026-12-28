#include "NinecraftApp.h"

#include <errno.h>
#include <csignal>

#include "platform/input/Mouse.h"
#include "platform/input/Multitouch.h"
#include "util/Profiler.h"

#include "world/item/Item.h"
#include "world/level/Level.h"
#include "world/level/biome/Biome.h"
#include "world/level/material/Material.h"
#include "world/entity/MobCategory.h"
//#include "world/level/storage/FolderMethods.h"
#include "locale/I18n.h"
#ifndef STANDALONE_SERVER
#include "client/CaptureMode.h"
#include "client/gui/screens/StartMenuScreen.h"
#endif
#include "client/player/LocalPlayer.h"
#ifndef STANDALONE_SERVER
#include "client/renderer/gles.h"
#include "client/renderer/Chunk.h"
#include "client/renderer/LevelRenderer.h"
#include "client/renderer/Tesselator.h"
#endif
// sorry for raknet dependency, but I'm too lazy to find another getTime method
#include <raknet/GetTime.h>
#include "network/RakNetInstance.h"
#include "network/ClientSideNetworkHandler.h"
#include "client/gui/Screen.h"
#ifndef STANDALONE_SERVER
#include "client/gui/screens/ProgressScreen.h"
#endif

//#include "world/entity/player/Inventory2.h"

#include "world/level/storage/ExternalFileLevelStorageSource.h"
#ifndef STANDALONE_SERVER
#include "client/renderer/Textures.h"
#include "client/renderer/entity/ItemRenderer.h"
#endif
#include "world/item/crafting/Recipes.h"
#include "world/level/tile/entity/TileEntity.h"
#ifndef STANDALONE_SERVER
#include "client/renderer/EntityTileRenderer.h"
#endif

bool NinecraftApp::_hasInitedStatics = false;

NinecraftApp::NinecraftApp() {
#ifdef ANDROID
    signal(SIGPIPE, SIG_IGN);
#endif
}

NinecraftApp::~NinecraftApp() {
    waitForGeneration();
#ifndef STANDALONE_SERVER
    delete _capture;
    if (level && !level->isClientSide) takeWorldSnapshot();
#endif
    teardown();
}

void NinecraftApp::init() {
    // Global initialization goes here
    Mth::initMth();

// If we're running Android, only initialize
// the first time class is instanced
#ifdef ANDROID
    if (!_hasInitedStatics) {
        _hasInitedStatics = true;
#endif
        Material::initMaterials();
        MobCategory::initMobCategories();
        Tile::initTiles();
        Item::initItems();
        Biome::initBiomes();
        TileEntity::initTileEntities();

#ifdef ANDROID
    }
#endif

#ifndef STANDALONE_SERVER
    initGLStates();
    Tesselator::instance.init();
#endif

    Minecraft::init();

    storageSource = new ExternalFileLevelStorageSource(externalStoragePath, externalCacheStoragePath);
    _running = false;

#ifndef STANDALONE_SERVER
    // Minecraft::init reads game_language from options.txt.
    I18n::loadLanguage(platform(), options.language);
    options.language = I18n::getCurrentLanguage().code;

    screenChooser.setScreen(SCREEN_STARTMENU);
    _capture = CaptureMode::fromEnvironment();
#endif
}

void NinecraftApp::teardown() {
    // On Android the next activity in this process uses them again
#ifndef ANDROID
    Biome::teardownBiomes();
    Item ::teardownItems();
    Tile ::teardownTiles();
    Material::teardownMaterials();
    Recipes ::teardownRecipes();
    TileEntity::teardownTileEntities();
#ifndef STANDALONE_SERVER
    if (EntityTileRenderer::instance != nullptr) {
        delete EntityTileRenderer::instance;
        EntityTileRenderer::instance = nullptr;
    }
#endif
#endif
#ifndef STANDALONE_SERVER
#ifdef DEBUG
    ItemRenderer::teardown_static();
#endif
    TileEntityRenderDispatcher::destroy();
#endif
}

void NinecraftApp::update() {
    PROFILE_FRAME();
    ++_frames;

    // Generate Multitouch active pointer list
    Multitouch::commit();

#ifndef STANDALONE_SERVER
    if (_capture) _capture->beforeFrame(*this);
#endif
    Minecraft::update();
#ifndef STANDALONE_SERVER
    if (_capture) _capture->afterFrame(*this);
#endif

    Mouse::reset2();

    // Restart the server if (our modded) RakNet reports an error
    if (level && raknetInstance->isProbablyBroken() && raknetInstance->isServer()) {
        restartServer();
    }

#ifndef NDEBUG
    updateStats();
#endif
}

void NinecraftApp::updateStats() {
#ifndef STANDALONE_SERVER
    if (Options::debugGl) LOGV("--------------------------------------------\n");

    const int64_t now = getTimeMs();

    if (now >= lastTime + 1000) {
        if (player) {
            LOGI(
                "{} fps   \t{:3} chunk updates.   ({:.2f}, {:.2f}, {:.2f})\n", _frames, Chunk::updates, player->x,
                player->y, player->z
            );
            Chunk::resetUpdates();
            LOGI("{}", levelRenderer->gatherStats1());
        } else {
            LOGI("{} fps\n", _frames);
        }

        lastTime = now;
        _frames = 0;
#ifdef GLDEBUG
        while (true) {
            int error = glGetError();
            if (error == GL_NO_ERROR) break;

            LOGE("OpenGL error {}\n", error);
        }
#endif
    }
#endif /* STANDALONE_SERVER */
}

void NinecraftApp::initGLStates() {
#ifndef STANDALONE_SERVER
    //glShadeModel2(GL_SMOOTH);
    //glClearDepthf(1.0f);
    glEnable2(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthRangef(0, 1);
    glEnable2(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.1f);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    glEnable2(GL_TEXTURE_2D);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_FASTEST);

    //glLineWidth(4);
#endif /* STANDALONE_SERVER */
}

void NinecraftApp::restartServer() {
    if (!level) return;

    for (auto i = std::ssize(level->players) - 1; i >= 0; --i) {
        Player* p = level->players[i];
        if (p != player) level->removeEntity(p);
    }

    raknetInstance->resetIsBroken();
    showMessage(I18n::get("multiplayer.serverRestarted"));
    hostMultiplayer(hostPort, hostMaxGuests);
    if (netCallback) netCallback->levelGenerated(level);
}

bool NinecraftApp::handleBack(bool isDown) {
    if (isGeneratingLevel) {
        return true;
    }
    if (level) {
        if (!isDown) {
            if (screen) {
                if (!screen->handleBackEvent(isDown)) {
                    if (player->containerMenu) player->closeContainer();
                    setScreen(nullptr);
                }
                return true;
            } else {
                pauseGame(true);
            }
            //leaveGame();
            return false;
        }
        return true;
    } else if (screen) {
        return screen->handleBackEvent(isDown);
    }
    return false;
}

void NinecraftApp::onGraphicsReset() {
#ifndef STANDALONE_SERVER
    initGLStates();
    Tesselator::instance.init();

    Minecraft::onGraphicsReset();
#endif
}
