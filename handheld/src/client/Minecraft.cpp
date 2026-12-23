#include "Minecraft.h"

#include "../network/RakNetInstance.h"
#include "../network/PortForwarding.h"
#include "../network/UpnpRouter.h"
#include <raknet/RakPeerInterface.h>
#include "../network/ClientSideNetworkHandler.h"
#include "../network/ServerSideNetworkHandler.h"
#include "../SharedConstants.h"
#include "../world/entity/player/Inventory.h"
#include "../world/level/chunk/ChunkCache.h"
#include "../world/level/tile/Tile.h"
#include "../world/level/storage/LevelStorageSource.h"
#include "../world/level/storage/LevelStorage.h"
#include "player/input/KeyboardInput.h"
#ifndef STANDALONE_SERVER
#include "player/input/touchscreen/TouchInputHolder.h"
#endif
#include "player/LocalPlayer.h"
#include "ClientId.h"
#include "gamemode/CreativeMode.h"
#include "gamemode/SurvivalMode.h"
#include "player/LocalPlayer.h"
#ifndef STANDALONE_SERVER
#include "particle/ParticleEngine.h"
#include "gui/Screen.h"
#include "gui/Font.h"
#include "gui/screens/play/CopyWorldScreen.h"
#include "sound/SoundEngine.h"
#endif
#include "../platform/CThread.h"
#include "../platform/input/Mouse.h"
#include "../AppPlatform.h"
#include "../Performance.h"
#include "../util/PerfTimer.h"
#include "../util/PerfRenderer.h"
#include "player/input/MouseBuildInput.h"

#include "../world/Facing.h"

#include "../network/packet/PlaceBlockPacket.h"

#include "player/input/IInputHolder.h"
#ifndef STANDALONE_SERVER
#include "player/input/touchscreen/TouchscreenInput.h"

#endif

#include "player/input/MouseTurnInput.h"
#include "../world/entity/MobFactory.h"
#include "../world/level/MobSpawner.h"
#include "../util/Mth.h"
#include "../network/packet/InteractPacket.h"
#ifndef STANDALONE_SERVER
#include "renderer/LightTexture.h"
#include "renderer/Textures.h"
#include "gui/screens/DeathScreen.h"
#include "gui/screens/DisconnectionScreen.h"
#endif

#include "../network/packet/RespawnPacket.h"
#include "IConfigListener.h"
#include "../world/entity/MobCategory.h"
#ifndef STANDALONE_SERVER
#include "gui/screens/inventory/FurnaceScreen.h"
#endif
#include "../world/Difficulty.h"
#include "../server/ServerLevel.h"
#ifdef CREATORMODE
#include "../server/CreatorLevel.h"
#endif
#include "../network/packet/AdventureSettingsPacket.h"
#include "../network/packet/SetSpawnPositionPacket.h"
#include "../network/command/CommandServer.h"
#include "gamemode/CreatorMode.h"
#include "../world/level/levelgen/synth/ImprovedNoise.h"
#ifndef STANDALONE_SERVER
#include "renderer/tileentity/TileEntityRenderDispatcher.h"
#endif

#ifndef STANDALONE_SERVER
#include "renderer/ptexture/FireTexture.h"
#include "renderer/ptexture/LavaSideTexture.h"
#include "renderer/ptexture/LavaTexture.h"
#include "renderer/ptexture/WaterSideTexture.h"
#include "renderer/ptexture/WaterTexture.h"
#include "renderer/GameRenderer.h"
#include "renderer/ItemInHandRenderer.h"
#include "renderer/LevelRenderer.h"
#include "renderer/WorldSnapshot.h"
#include "renderer/entity/EntityRenderDispatcher.h"
#include "gui/Screen.h"
#include "gui/Font.h"
#include "gui/screens/play/CopyWorldScreen.h"
#include "sound/SoundEngine.h"

static void checkGlError(const char* tag) {
#ifdef GLDEBUG
    while (1) {
        const int errCode = glGetError();
        if (errCode == GL_NO_ERROR) break;

        LOGE("################\nOpenGL-error @ {} : #{}\n", tag, errCode);
    }
#endif /*GLDEBUG*/
}
#endif

#if defined(_MSC_VER)
#pragma warning(disable : 4355) // 'this' pointer in initialization list which is perfectly legal
#endif

bool Minecraft::useAmbientOcclusion = true;

Minecraft::Minecraft()
    :
#ifndef STANDALONE_SERVER
      screenChooser(this),
      gui(this),
#endif
      lastUpdateTime(getTimeS()),
      timer(20) {
    //#ifdef ANDROID

    raknetInstance = new RakNetInstance();
    portForwarding.reset(new PortForwarding(makeUpnpRouter));
#ifndef STANDALONE_SERVER
    soundEngine = new SoundEngine((float)SoundEngine::SOUND_DISTANCE);
    soundEngine->init(this, &options);
#endif
    //setupPieces();
}

Minecraft::~Minecraft() {
    delete netCallback;
    delete raknetInstance;
#ifndef STANDALONE_SERVER
    delete levelRenderer;
    delete gameRenderer;
    delete particleEngine;

    delete soundEngine;
#endif
    delete gameMode;
#ifndef STANDALONE_SERVER
    delete font;
    delete textures;

    if (screen != nullptr) {
        delete screen;
        screen = nullptr;
    }
#endif
    if (level != nullptr) {
        level->saveGame();
        if (level->getChunkSource()) level->getChunkSource()->saveAll(true);
        delete level->getLevelStorage();
        delete level;
        level = nullptr;
    }

    //delete player;
    delete user;
    delete inputHolder;

    delete storageSource;
    delete _perfRenderer;
    delete _commandServer;

#ifndef STANDALONE_SERVER
    EntityRenderDispatcher::destroy();
#endif
}

// Only called by server
void Minecraft::selectLevel(const std::string& levelId, const std::string& levelName, const LevelSettings& settings) {
#if defined(CREATORMODE)
    level = new CreatorLevel(
#else
    level = new ServerLevel(
#endif
        storageSource->selectLevel(levelId, false), levelName, settings, SharedConstants::GeneratorVersion
    );

    // note: settings is useless beyond this point, since it's
    //       either copied to LevelData (or LevelData read from file)
    setLevel(level, "Generating level");
    setIsCreativeMode(level->getLevelData()->getGameType() == GameType::Creative);
    _running = true;
}

void Minecraft::
    setLevel(Level* level, const std::string& message /* ="" */, LocalPlayer* forceInsertPlayer /* = nullptr */) {
    cameraTargetPlayer = nullptr;
    LOGI("Seed is {}\n", level->getSeed());

    if (level != nullptr) {
        level->raknetInstance = raknetInstance;
        gameMode->initLevel(level);

        if (!player && forceInsertPlayer) {
            player = forceInsertPlayer;
            player->resetPos(false);
            //level->addEntity(forceInsertPlayer);
        } else if (player != nullptr) {
            player->resetPos(false);
            if (level != nullptr) {
                level->addEntity(player);
            }
        }
        this->level = level;
        _hasSignaledGeneratingLevelFinished = false;
#ifdef STANDALONE_SERVER
        const bool threadedLevelCreation = false;
#else
        const bool threadedLevelCreation = true;
#endif

        if (threadedLevelCreation) {
            // Threaded
            // "Lock"
            isGeneratingLevel = true;
            generateLevelThread = new CThread(Minecraft::prepareLevel_tspawn, this);
        } else {
            // Non-threaded
            generateLevel("Currently not used", level);
        }
    } else {
        player = nullptr;
    }

    this->lastTickTime = 0;
    this->_running = true;
}

void Minecraft::leaveGame(bool renameLevel /*=false*/) {
    if (!closeLevel(renameLevel)) return;
#ifndef STANDALONE_SERVER
    if (renameLevel)
        setScreen(new CopyWorldScreen(LevelStorageSource::getTempLevelId(getClientId().getCopyNumber())));
    else
        screenChooser.setScreen(SCREEN_STARTMENU);
#endif
}

void Minecraft::onDisconnected(const std::string& reason) {
    disconnectionReason = reason;
}

void Minecraft::showDisconnection() {
    if (isGeneratingLevel || !_hasSignaledGeneratingLevelFinished) return;

    // The open screen closes first, it may need the level
#ifndef STANDALONE_SERVER
    setScreen(new DisconnectionScreen(disconnectionReason));
#endif
    closeLevel(false);
    disconnectionReason.clear();
}

const ClientId& Minecraft::getClientId() {
    if (!clientId) clientId.reset(new ClientId(externalStoragePath));
    return *clientId;
}

bool Minecraft::closeLevel(bool save) {
    if (isGeneratingLevel || !_hasSignaledGeneratingLevelFinished) return false;

    bool saveLevel = level && (!level->isClientSide || save);

    raknetInstance->disconnect();
    portForwarding->close();
    if (saveLevel) {
        takeWorldSnapshot();
        level->saveGame();
        // If server or wanting to save level as client, save all unsaved chunks!
        level->getChunkSource()->saveAll(true);
    }

    LOGI("Clearing levels\n");

    cameraTargetPlayer = nullptr;
#ifndef STANDALONE_SERVER
    levelRenderer->setLevel(nullptr);
    particleEngine->setLevel(nullptr);
#endif
    LOGI("Erasing callback\n");
    delete netCallback;
    netCallback = nullptr;

    LOGI("Erasing level\n");
    if (level != nullptr) {
        delete level->getLevelStorage();
        delete level;
        level = nullptr;
    }
    //delete player;
    player = nullptr;
    cameraTargetPlayer = nullptr;

    _running = false;
#ifndef STANDALONE_SERVER
    gui.chat.clear();
#endif
    return true;
}

void Minecraft::takeWorldSnapshot() {
#ifndef STANDALONE_SERVER
    if (!isLevelGenerated() || !player || !player->isAlive() || cameraTargetPlayer != player) return;
    const LevelStorage* storage = level->getLevelStorage();
    const std::string folder = storage ? storage->getFolder() : "";
    if (!folder.empty()) WorldSnapshot::take(*this, folder + "/" + WorldSnapshot::FileName);
#endif
}

void Minecraft::prepareLevel(const std::string& title) {
    LOGI("status: 1\n");
    progressStageStatusId = 1;

    Stopwatch A, B, C, D;
    A.start();

    Stopwatch L;

    int Max = CHUNK_CACHE_WIDTH * CHUNK_CACHE_WIDTH;
    int pp = 0;
    for (int x = 8; x < (CHUNK_CACHE_WIDTH * CHUNK_WIDTH); x += CHUNK_WIDTH) {
        for (int z = 8; z < (CHUNK_CACHE_WIDTH * CHUNK_WIDTH); z += CHUNK_WIDTH) {
            progressStagePercentage = 100 * pp++ / Max;
            //printf("level generation progress %d\n", progressStagePercentage);
            B.start();
            level->getTile(x, 64, z);
            B.stop();
            L.start();
            // The generator looks at the light
            if (level->isNew()) level->updateLights();
            L.stop();
        }
    }
    A.stop();
    L.start();
    level->updateLights();
    L.stop();

    C.start();
    for (int x = 0; x < CHUNK_CACHE_WIDTH; x++) {
        for (int z = 0; z < CHUNK_CACHE_WIDTH; z++) {
            LevelChunk* chunk = level->getChunk(x, z);
            if (chunk && !chunk->createdFromSave) {
                chunk->unsaved = false;
                chunk->clearUpdateMap();
            }
        }
    }
    C.stop();

    LOGI("status: 3\n");
    progressStageStatusId = 3;
    if (level->isNew()) {
        level->setInitialSpawn(); // @note: should obviously be called from Level itself
        level->saveLevelData();
        level->getChunkSource()->saveAll(false);
        level->saveGame();
    } else {
        level->saveLevelData();
        level->loadEntities();
    }

    progressStagePercentage = -1;
    progressStageStatusId = 2;
    LOGI("status: 2\n");

    D.start();
    level->prepare();
    D.stop();

    A.print("Generate level: ");
    L.print(" - light: ");
    B.print(" - getTl: ");
    C.print(" - clear: ");
    D.print(" - prepr: ");
    progressStageStatusId = 0;
}

void Minecraft::update() {
    double now = getTimeS();
    deltaTime = now - lastUpdateTime;
    lastUpdateTime = now;
    //LOGI("Enter Update\n");

    if (Options::debugGl) LOGI(">>>>>>>>>>\n");

    TIMER_PUSH("root");

    //if (level) {
    //  LOGI("numplayers: {}\n", level->players.size());
    //  for (int i = 0; i < level->players.size(); ++i) {
    //      Player* p = level->players[i];
    //      bool inEnt = std::find(level->entities.begin(), level->entities.end(), p) != level->entities.end();
    //      LOGI("  {}, {}, {} - in? {}\n", static_cast<const void*>(p), p->entityId, p->owner.ToUint32(p->owner), inEnt);
    //  }
    //}

    if (pause && level != nullptr) {
        float lastA = timer.a;
        timer.advanceTime();
        timer.a = lastA;
    } else {
        timer.advanceTime();
    }

    if (raknetInstance) {
        raknetInstance->runEvents(netCallback);
    }

    TIMER_PUSH("tick");
    int toTick = timer.ticks;
    for (int i = 0; i < toTick; ++i, ++ticks)
        tick(i, toTick - 1);

    TIMER_POP_PUSH("updatelights");
    if (level && !isGeneratingLevel) {
        level->updateLights();
    }
    TIMER_POP();

#ifndef STANDALONE_SERVER
    if (gameMode != nullptr) gameMode->render(timer.a);
    TIMER_PUSH("sound");
    soundEngine->update(player, timer.a);
    TIMER_POP_PUSH("render");
    gameRenderer->render(timer.a);
    TIMER_POP();
#else
    CThread::sleep(1);
#endif
#ifndef STANDALONE_SERVER
    Multitouch::resetThisUpdate();
#endif
    TIMER_POP();
#ifndef STANDALONE_SERVER
    checkGlError("Update finished");

    if (options.renderDebug) {
        if (!PerfTimer::enabled) {
            PerfTimer::reset();
            PerfTimer::enabled = true;
        }

        //TIMER_PUSH("debugfps");
        _perfRenderer->renderFpsMeter(1);
        checkGlError("render debug");
        //TIMER_POP();
    } else {
        PerfTimer::enabled = false;
    }
#endif
    //LOGI("Exit Update\n");
}

void Minecraft::tick(int nTick, int maxTick) {
    if (!disconnectionReason.empty()) showDisconnection();
    if (missTime > 0) missTime--;
#ifndef STANDALONE_SERVER
    if (!screen && player) {
        if (player->health <= 0) {
            setScreen(new DeathScreen());
        }
    }
#endif
    TIMER_PUSH("gameMode");
    if (level && !pause) {
        gameMode->tick();
    }

    PortForwardingStatus forwarding;
    // The opening is in the pause screen, the chat tells the answer of the router
    if (isLevelGenerated() && portForwarding->takeChange(forwarding) &&
        forwarding.state != PortForwardingStatus::Opening) {
        const std::string text = describePortForwarding(forwarding);
        if (!text.empty()) showMessage(text);
    }

    TIMER_POP_PUSH("commandServer");
    if (level && _commandServer) {
        _commandServer->tick();
    }

    TIMER_POP_PUSH("input");
    tickInput();
#ifndef STANDALONE_SERVER
    TIMER_POP_PUSH("gui");
    if (player) gui.tick();
#endif
    //
    // Ongoing level generation in a (perhaps) different thread. When it's
    // ready, _levelGenerated() is called once and any threads are deleted.
    //
    if (isGeneratingLevel) {
        return;
    } else if (!_hasSignaledGeneratingLevelFinished) {
        if (generateLevelThread) {
            delete generateLevelThread;
            generateLevelThread = nullptr;
        }
        _levelGenerated();
    }

    //
    // Normal game loop, run before or efter level generation
    //
    if (level != nullptr) {
        if (!pause) {
#ifndef STANDALONE_SERVER
            TIMER_POP_PUSH("gameRenderer");
            gameRenderer->tick(nTick, maxTick);

            TIMER_POP_PUSH("levelRenderer");
            levelRenderer->tick();
#endif
            if (!level->isClientSide && level->difficulty != options.difficulty) {
                level->difficulty = options.difficulty;
                raknetInstance->send(new AdventureSettingsPacket(level->adventureSettings, level->difficulty));
            }

            TIMER_POP_PUSH("level");
            level->tickEntities();
            level->tick();
#ifndef STANDALONE_SERVER
            TIMER_POP_PUSH("animateTick");
            if (player) {
                level->animateTick(Mth::floor(player->x), Mth::floor(player->y), Mth::floor(player->z));
            }
            TIMER_POP_PUSH("particles");
            particleEngine->tick();
#endif
        }
    }
#ifndef STANDALONE_SERVER
    if (!pause && !(screen && !screen->renderGameBehind())) {
        if (nTick == maxTick && options.animateTextures) {
            TIMER_POP_PUSH("textures");
            textures->tick(true);
        }
    }
    if (screen) {
        screenMutex = true;
        screen->tick();
        screenMutex = false;
    }

    // @note: fix to keep "isPressed" and "isReleased" as long as necessary.
    //      Most likely keyboard and mouse could/should be reset here as well.
    Multitouch::reset();
#endif
    TIMER_POP();
}

//@port: add levels cache
void Minecraft::onUpdatedClient(int major, int minor, int patch, int beta) {
    int old = SharedConstants::getVersionCode(major, minor, patch, 0);
    if (old < SharedConstants::getVersionCode(0, 8, 1, 0)) {
        storageSource->clearCache();
    }
}

class InputRAII
{
public:
    ~InputRAII() {
#ifndef STANDALONE_SERVER
        Mouse::reset();
        Keyboard::reset();
#endif
    }
};

void Minecraft::tickInput() {
#ifndef STANDALONE_SERVER
    InputRAII raiiInput;

    if (isScreenCovering()) {
        screenMutex = true;
        screen->updateEvents();
        //screen->updateSetScreen();
        screenMutex = false;
        if (hasScheduledScreen) {
            setScreen(scheduledScreen);
            scheduledScreen = nullptr;
            hasScheduledScreen = false;
        }
        return;
    }

    if (!player) {
        return;
    }

    bool mouseDiggable;
    bool allowGuiClicks;
    if (useTouchscreen()) {
        mouseDiggable = !gui.hotbar.isInside(Mouse::getX(), Mouse::getY());
        allowGuiClicks = true;
    } else {
        mouseDiggable = true;
        allowGuiClicks = !mouseGrabbed;
    }

    TIMER_PUSH("mouse");
    while (Mouse::next()) {
        //if (Mouse::getButtonState(MouseAction::ACTION_LEFT))
        //  LOGI("mouse-down-at: {}, {}\n", Mouse::getX(), Mouse::getY());
        const MouseAction e = Mouse::getEvent();
        gui.hotbar.trackHold(e);
        const int64_t passedTime = getTimeMs() - lastTickTime;
        if (passedTime > 200) continue; // @note: As long Mouse::clear CLEARS the whole buffer, it's safe to break here
        // But since it might be rewritten anyway (and hopefully there aren't a lot of messages, we just continue.

#ifdef PLATFORM_DESKTOP // If clicked when not having focus, get focus @keyboard
        if (!mouseGrabbed) {
            if (!screen && e.data == MouseAction::DATA_DOWN) {
                grabMouse();
            }
        }
#endif

        if (e.action == MouseAction::ACTION_LEFT && e.data == MouseAction::DATA_DOWN) {
            if (allowGuiClicks && gui.hotbar.isInside(e.x, e.y)) {
                gui.hotbar.click(e.x, e.y);
            } else if (!screen && mouseDiggable && !useTouchscreen()) {
                handleMouseClick(MouseAction::ACTION_LEFT);
            }
        }

        if (e.action == MouseAction::ACTION_RIGHT && e.data == MouseAction::DATA_DOWN) {
            if (!screen && mouseDiggable && !useTouchscreen()) {
                handleMouseClick(MouseAction::ACTION_RIGHT);
            }
        }

        if (e.action == MouseAction::ACTION_WHEEL) {
            Inventory* v = player->inventory;
            int numSlots = gui.hotbar.getItemSlots();
            int slot = (v->selected - e.dy + numSlots) % numSlots;
            v->selectSlot(slot);
        }
        /*
        if (mouseDiggable && options.useMouseForDigging) {
            if (Mouse::getEventButton() == MouseAction::ACTION_LEFT && Mouse::getEventButtonState()) {
                handleMouseClick(MouseAction::ACTION_LEFT);
                lastClickTick = ticks;
            }
            if (Mouse::getEventButton() == MouseAction::ACTION_RIGHT && Mouse::getEventButtonState()) {
                handleMouseClick(MouseAction::ACTION_RIGHT);
                lastClickTick = ticks;
            }
        }
        */
    }

    TIMER_POP_PUSH("keyboard");
    while (Keyboard::next()) {
        int key = Keyboard::getEventKey();
        bool isPressed = (Keyboard::getEventKeyState() == KeyboardAction::KEYDOWN);
        player->setKey(key, isPressed);

        if (isPressed) {
            gui.handleKeyPressed(key);

#if defined(PLATFORM_DESKTOP) //|| defined(_DEBUG) || defined(DEBUG)
            if (key >= '0' && key <= '9') {
                int digit = key - '0';
                int slot = digit - 1;

                if (gui.hotbar.isItemSlot(slot)) player->inventory->selectSlot(slot);

#if defined(WIN32) && defined(DEBUG)
                // network debugging? (??)
                if (digit >= 1 && GetAsyncKeyState(VK_CONTROL) < 0) {
                    // Set adventure settings here!
                    AdventureSettingsPacket p(level->adventureSettings);
                    p.toggle((AdventureSettingsPacket::Flags)(1 << slot));
                    p.fillIn(level->adventureSettings);
                    raknetInstance->send(p);
                }
                if (digit == 0) {
                    Pos pos((int)player->x, (int)player->y - 1, (int)player->z);
                    SetSpawnPositionPacket p(pos);
                    raknetInstance->send(p);
                }
#endif
            }
#endif
#if defined(PLATFORM_DESKTOP)
            if (key == Keyboard::KEY_E) {
                screenChooser.setScreen(SCREEN_INVENTORY);
            }
            if (key == options.keyChat.key && !screen) {
                screenChooser.setScreen(SCREEN_CHAT);
            }
            if (key == Keyboard::KEY_F1) {
                options.toggle(&Options::Option::HIDE_GUI, 1);
            }
#endif
#if defined(DEBUG)
            if (key == Keyboard::KEY_F) {
                options.isFlying = !options.isFlying;
                player->noPhysics = options.isFlying;
            }

            if (key == Keyboard::KEY_F5) {
                options.thirdPersonView = !options.thirdPersonView;
                /*
                    ImprovedNoise noise;
                    for (int i = 0; i < 16; ++i)
                        printf("%d\t%f\n", i, noise.grad2(i, 3, 8));
                    */
            }

            if (key == Keyboard::KEY_O) {
                useAmbientOcclusion = !useAmbientOcclusion;
                options.ambientOcclusion = useAmbientOcclusion;
                levelRenderer->allChanged();
            }

            if (key == Keyboard::KEY_L) options.viewDistance = (options.viewDistance + 1) % 4;

            if (key == Keyboard::KEY_U) {
                onGraphicsReset();
                player->heal(100);
            }

            if (key == Keyboard::KEY_B) // Toggle the game mode
                setIsCreativeMode(!isCreativeMode());

            if (key == Keyboard::KEY_P) // Step forward in time
                level->setTime(level->getTime() + 1000);

            if (key == Keyboard::KEY_Y) {
                textures->reloadAll();
                player->hurtTo(2);
            }
            if (key == Keyboard::KEY_Z) {
                for (int i = 0; i < 1; ++i) {
                    Mob* mob = nullptr;
                    int forceId = 0; //MobTypes::Sheep;

                    int types[] = {
                        MobTypes::Sheep,
                        MobTypes::Pig,
                        MobTypes::Chicken,
                        MobTypes::Cow,
                    };

                    int mobType = (forceId > 0) ? forceId : types[Mth::random(sizeof(types) / sizeof(int))];
                    mob = MobFactory::CreateMob(mobType, level);

                    //((Animal*)mob)->setAge(-1000);
                    float dx = 4 - 8 * Mth::random() + 4 * Mth::sin(Mth::DEGRAD * player->yRot);
                    float dz = 4 - 8 * Mth::random() + 4 * Mth::cos(Mth::DEGRAD * player->yRot);
                    float yRot = Mth::random() * 360;
                    if (mob &&
                        !MobSpawner::addMob(level, mob, player->x + dx, player->y, player->z + dz, yRot, 0, true))
                        delete mob;
                }
            }

            if (key == Keyboard::KEY_X) {
                const EntityList& entities = level->getAllEntities();
                for (auto i = std::ssize(entities) - 1; i >= 0; --i) {
                    Entity* e = entities[i];
                    if (!e->isPlayer()) level->removeEntity(e);
                }
            }

            if (key == Keyboard::KEY_C /*|| key == 4*/) {
                player->inventory->clearInventoryWithDefault();
                // @todo: Add saving here for benchmarking
            }
            if (key == Keyboard::KEY_O) {
                for (int i = Inventory::MAX_SELECTION_SIZE; i < player->inventory->getContainerSize(); ++i)
                    if (player->inventory->getItem(i)) player->inventory->dropSlot(i, false);
            }
            if (key == Keyboard::KEY_F3) {
                options.renderDebug = !options.renderDebug;
            }
            if (key == Keyboard::KEY_M) {
                options.difficulty =
                    (options.difficulty == Difficulty::PEACEFUL) ? Difficulty::NORMAL : Difficulty::PEACEFUL;
                //setIsCreativeMode( !isCreativeMode() );
            }

            if (key == Keyboard::KEY_K) {
                for (int i = 0; i < 5 * SharedConstants::TicksPerSecond; ++i)
                    level->tick();
            }

            if (options.renderDebug) {
                if (key >= '0' && key <= '9') {
                    _perfRenderer->debugFpsMeterKeyPress(key - '0');
                }
            }
            if (key == Keyboard::KEY_F10) {
                options.toggle(&Options::Option::USE_TOUCHSCREEN, 1);
            }
#ifndef OPENGL_ES
            if (key == Keyboard::KEY_P) {
                static bool isWireFrame = false;
                isWireFrame = !isWireFrame;
                glPolygonMode(GL_FRONT, isWireFrame ? GL_LINE : GL_FILL);
            }
#endif
#endif

            if (key == Keyboard::KEY_ESCAPE) pauseGame(false);
        }

        //if (!isPressed) LOGI("Key released: {}\n", key);

        if (useTouchscreen() && !options.useMouseForDigging) {
            const int64_t passedTime = getTimeMs() - lastTickTime;
            if (passedTime > 200) continue;

            // Destroy and attack is on same button
            if (key == options.keyDestroy.key && isPressed) {
                BuildActionIntention bai(BuildActionIntention::BAI_REMOVE | BuildActionIntention::BAI_ATTACK);
                handleBuildAction(&bai);
            } else // Build and use/interact is on same button
                if (key == options.keyUse.key && isPressed) {
                    BuildActionIntention bai(BuildActionIntention::BAI_BUILD | BuildActionIntention::BAI_INTERACT);
                    handleBuildAction(&bai);
                }
        }
    }

    TIMER_POP_PUSH("tickbuild");
    BuildActionIntention bai;
    // @note: This might be a problem. This method is polling based here, but
    //        event based when using mouse (or keys..), and in java. Not quite
    //        sure just yet what way to go.
    bool buildHandled = inputHolder->getBuildInput()->tickBuild(player, &bai);
    if (buildHandled) {
        if (!bai.isRemoveContinue()) handleBuildAction(&bai);
    }

    bool isTryingToDestroyBlock =
        (buildHandled && bai.isRemove()) ||
        (!useTouchscreen() &&
         (options.useMouseForDigging ? (Mouse::isButtonDown(MouseAction::ACTION_LEFT) && mouseDiggable)
                                     : Keyboard::isKeyDown(options.keyDestroy.key)));

    TIMER_POP_PUSH("handlemouse");
    if (!useTouchscreen()) {
        handleMouseDown(MouseAction::ACTION_LEFT, isTryingToDestroyBlock);
    } else {
        handleMouseDown(MouseAction::ACTION_LEFT, isTryingToDestroyBlock || (buildHandled && bai.isInteract()));
    }

    lastTickTime = getTimeMs();

    // we have (hopefully) handled the keyboard & mouse queue and it
    // can now be emptied. If wanted, the reset could be changed to:
    // index -= numRead; // then this code doesn't have to be placed here
    // + it prepares for tick not handling all or any events.
    // update: RAII'ing instead, see above
    //Keyboard::reset();
    //Mouse::reset();

    TIMER_POP();
#endif
}

void Minecraft::handleMouseDown(int button, bool down) {
#ifndef STANDALONE_SERVER
    if (player->isUsingItem()) {
        const bool isUseHeld = useTouchscreen() ? down : Mouse::isButtonDown(MouseAction::ACTION_RIGHT);
        if (!isUseHeld && !Keyboard::isKeyDown(options.keyUse.key)) gameMode->releaseUsingItem(player);
        return;
    }
    if (player->isSleeping()) {
        return;
    }
    if (button == MouseAction::ACTION_LEFT && missTime > 0) return;
    if (down && hitResult.type == TILE && button == MouseAction::ACTION_LEFT && !hitResult.indirectHit) {
        int x = hitResult.x;
        int y = hitResult.y;
        int z = hitResult.z;
        gameMode->continueDestroyBlock(x, y, z, hitResult.f);
        particleEngine->crack(x, y, z, hitResult.f);
        player->swing();
    } else {
        gameMode->stopDestroyBlock();
    }
#endif
}

void Minecraft::handleMouseClick(int button) {
    BuildActionIntention bai;

    if (button == MouseAction::ACTION_LEFT) {
        // Only a held button waits after a swing into the air
        missTime = 0;
        bai = BuildActionIntention(BuildActionIntention::BAI_REMOVE | BuildActionIntention::BAI_ATTACK);
    } else if (button == MouseAction::ACTION_RIGHT) {
        bai = BuildActionIntention(BuildActionIntention::BAI_BUILD | BuildActionIntention::BAI_INTERACT);
    }

    handleBuildAction(&bai);
}

void Minecraft::handleBuildAction(BuildActionIntention* action) {
#ifndef STANDALONE_SERVER
    if (action->isRemove()) {
        if (missTime > 0 && hitResult.type != ENTITY) return;
        player->swing();
    }
    if (player->isUsingItem()) return;
    bool mayUse = true;

    if (!hitResult.isHit()) {
        if (action->isRemove() && !gameMode->isCreativeType()) {
            missTime = 10;
        }
    } else if (hitResult.type == ENTITY) {
        if (action->isAttack()) {
            player->swing();
            //LOGI("attacking!\n");
            InteractPacket packet(InteractPacket::Attack, player->entityId, hitResult.entity->entityId);
            raknetInstance->send(packet);
            gameMode->attack(player, hitResult.entity);
        } else if (action->isInteract()) {
            if (hitResult.entity->interactPreventDefault()) mayUse = false;
            //LOGI("interacting!\n");
            InteractPacket packet(InteractPacket::Interact, player->entityId, hitResult.entity->entityId);
            raknetInstance->send(packet);
            gameMode->interact(player, hitResult.entity);
        }
    } else if (hitResult.type == TILE) {
        int x = hitResult.x;
        int y = hitResult.y;
        int z = hitResult.z;
        int face = hitResult.f;

        int oldTileId = level->getTile(x, y, z);
        Tile* oldTile = Tile::tiles[oldTileId];

        //bool tryDestroyBlock = false;

        if (action->isRemove()) {
            if (!oldTile) return;

            //LOGI("tile: {} - {}, {}, {}. b: {:f} - {:f}\n", oldTile->getDescriptionId(), x, y, z, oldTile->getBrightness(level, x, y, z), oldTile->getBrightness(level, x, y+1, z));
            gameMode->startDestroyBlock(x, y, z, hitResult.f);
        } else {
            ItemInstance* item = player->inventory->getSelected();
            if (gameMode->useItemOn(player, level, item, x, y, z, face, hitResult.pos)) {
                mayUse = false;
                player->swing();
            }
            if (item && item->count <= 0) {
                player->inventory->clearSlot(player->inventory->selected);
            }
            //} else if (item && item->count != oldCount) {
            //    gameRenderer->itemInHandRenderer->itemPlaced();
            //}
        }
    }
    if (mayUse && action->isInteract()) {
        ItemInstance* item = player->inventory->getSelected();
        if (item && !player->isUsingItem()) {
            if (gameMode->useItem(player, level, item)) {
                gameRenderer->itemInHandRenderer->itemUsed();
            }
            if (item && item->count <= 0) {
                player->inventory->clearSlot(player->inventory->selected);
            }
        }
    }
#endif
}

bool Minecraft::isOnlineClient() {
    return (level != nullptr && level->isClientSide);
}

bool Minecraft::isOnline() {
    return netCallback != nullptr;
}

void Minecraft::pauseGame(bool isBackPaused) {
#ifndef STANDALONE_SERVER
    if (screen != nullptr) return;
    screenChooser.setScreen(SCREEN_PAUSE);
#endif
}
void Minecraft::gameLostFocus() {
#ifndef STANDALONE_SERVER
    if (screen != nullptr) {
        screen->lostFocus();
    }
#endif
}

void Minecraft::setScreen(Screen* screen) {
#ifndef STANDALONE_SERVER
    gui.hotbar.cancelHold();
    Mouse::reset();
    Multitouch::reset();
    Multitouch::resetThisUpdate();

    if (screenMutex) {
        hasScheduledScreen = true;
        scheduledScreen = screen;
        return;
    }

    if (screen == nullptr && level == nullptr) screen = screenChooser.createScreen(SCREEN_STARTMENU);

    if (this->screen != nullptr) {
        this->screen->blurTextBox();
        this->screen->removed();
        delete this->screen;
    }

    this->screen = screen;
    if (screen != nullptr) {
        releaseMouse();
        screen->init(this, Gui::scale.lengthOf(width), Gui::scale.lengthOf(height));

        if (screen->isInGameScreen() && level) {
            level->saveLevelData();
            level->saveGame();
        }

        //noRender = false;
    } else {
        grabMouse();
    }
#endif
}

void Minecraft::grabMouse() {
#ifndef STANDALONE_SERVER
    if (mouseGrabbed || !mouseGrabAllowed) return;
    mouseGrabbed = true;
    if (!useTouchscreen()) {
        mouseHandler.grab();
    }
    //setScreen(NULL);
#endif
}

void Minecraft::releaseMouse() {
#ifndef STANDALONE_SERVER
    if (!mouseGrabbed) {
        return;
    }
    if (player) {
        player->releaseAllKeys();
    }
    mouseGrabbed = false;
    mouseHandler.release();
#endif
}

bool Minecraft::isScreenCovering() {
#ifndef STANDALONE_SERVER
    return screen && !screen->passEvents;
#else
    return false;
#endif
}

bool Minecraft::useTouchscreen() {
    return !_supportsNonTouchscreen || options.useTouchScreen;
}
bool Minecraft::supportNonTouchScreen() {
    return _supportsNonTouchscreen;
}
void Minecraft::init() {
    _supportsNonTouchscreen = !platform()->supportsTouchscreen();
    options.init(this, externalStoragePath);
#ifndef STANDALONE_SERVER
    externalServers.load(externalStoragePath + "/external_servers.txt");
    checkGlError("Init enter");

    LOGI("IS TOUCHSCREEN? {}\n", static_cast<int>(options.useTouchScreen));

    textures = new Textures(&options, platform());
    textures->addDynamicTexture(new WaterTexture());
    textures->addDynamicTexture(new WaterSideTexture());
    textures->addDynamicTexture(new LavaTexture());
    textures->addDynamicTexture(new LavaSideTexture());
    textures->addDynamicTexture(new FireTexture());

    levelRenderer = new LevelRenderer(this);
    gameRenderer = new GameRenderer(this);
    particleEngine = new ParticleEngine(level, textures);

    // Platform specific initialization here
    font = new Font(&options, "font/default8.png", textures, platform());

    _perfRenderer = new PerfRenderer(this, font);

    checkGlError("Init complete");
#endif

    user = new User("TestUser", "");
    setIsCreativeMode(false); // false means it's Survival Mode
#ifndef STANDALONE_SERVER
    // The server has its own settings, options.txt in the same folder is of the game
    reloadOptions();
#endif
}

void Minecraft::setSize(int w, int h) {
#ifndef STANDALONE_SERVER
    width = w;
    height = h;

    Gui::scale =
        GuiScale::choose({width, height, platform()->getPixelsPerMillimeter(), useTouchscreen()}, options.guiSize);

    const float pixelsPerMillimeter = options.getProgressValue(&Options::Option::PIXELS_PER_MILLIMETER);
    pixelCalc.setPixelsPerMillimeter(pixelsPerMillimeter);
    pixelCalcUi.setPixelsPerMillimeter(Gui::scale.toGui(pixelsPerMillimeter));

    Config config = createConfig(this);
    gui.onConfigChanged(config);

    if (screen) screen->setSize(Gui::scale.lengthOf(width), Gui::scale.lengthOf(height));

    if (inputHolder) inputHolder->onConfigChanged(config);
#endif /* STANDALONE_SERVER */
}

void Minecraft::reloadOptions() {
    const bool wasTouchscreen = useTouchscreen();
    options.update();
    options.useTouchScreen = useTouchscreen();
    options.save();

    if (wasTouchscreen != useTouchscreen() || inputHolder == nullptr) _reloadInput();

    user->name = options.username;

    LOGI("Reloading-options\n");

    setSize(width, height);
}

void Minecraft::_reloadInput() {
#ifndef STANDALONE_SERVER
    delete inputHolder;

    if (useTouchscreen()) {
        inputHolder = new TouchInputHolder(this, &options);
    } else {
        inputHolder = new CustomInputHolder(
            new KeyboardInput(&options), new MouseTurnInput(MouseTurnInput::MODE_DELTA, width / 2, height / 2),
            new MouseBuildInput()
        );
    }

    mouseHandler.setTurnInput(inputHolder->getTurnInput());
    if (level && player) {
        player->input = inputHolder->getMoveInput();
    }
#endif
}

//
// Multiplayer
//
void Minecraft::locateMultiplayer() {
    isLookingForMultiplayer = true;

    raknetInstance->pingForHosts(19132);
    netCallback = new ClientSideNetworkHandler(this, raknetInstance);
}

void Minecraft::cancelLocateMultiplayer() {
    isLookingForMultiplayer = false;

    raknetInstance->stopPingForHosts();

    delete netCallback;
    netCallback = nullptr;
}

bool Minecraft::joinMultiplayer(const PingedCompatibleServer& server) {
    joinedServer.reset(new PingedCompatibleServer(server));
    if (isLookingForMultiplayer && netCallback) {
        isLookingForMultiplayer = false;
        return raknetInstance->connect(server.address.ToString(false), server.address.GetPort());
    }
    return false;
}

bool Minecraft::hostMultiplayer(int port, int maxGuests) {
    // Tear down last instance
    raknetInstance->disconnect();
    delete netCallback;
    netCallback = nullptr;

    netCallback = new ServerSideNetworkHandler(this, raknetInstance);
    hostPort = port;
    hostMaxGuests = maxGuests;
    const bool isHosting = raknetInstance->host(user->name, port, maxGuests);
    updatePortForwarding();
    return isHosting;
}

void Minecraft::updatePortForwarding() {
    const RakNet::RakPeerInterface* peer = raknetInstance->getPeer();
    const bool isHosting = netCallback && raknetInstance->isServer() && peer && peer->IsActive();
#ifdef STANDALONE_SERVER
    const bool isWanted = options.upnp;
#else
    const bool isWanted = options.upnp && options.serverVisible;
#endif
    if (isHosting && isWanted)
        portForwarding->open(hostPort);
    else
        portForwarding->close();
}

void Minecraft::showMessage(const std::string& text) {
#ifndef STANDALONE_SERVER
    gui.addMessage(text);
#else
    LOGI("{}\n", text);
#endif
}

//
// Level generation
//
/*static*/

void* Minecraft::prepareLevel_tspawn(void* p_param) {
    Minecraft* mc = (Minecraft*)p_param;
    mc->generateLevel("Currently not used", mc->level);
    return nullptr;
}

void Minecraft::generateLevel(const std::string& message, Level* level) {
    Stopwatch s;
    s.start();
    prepareLevel(message);
    s.stop();
    s.print("Level generated: ");

    // "Unlock"
    isGeneratingLevel = false;
}

void Minecraft::_levelGenerated() {
#ifndef STANDALONE_SERVER
    if (player == nullptr) {
        player = (LocalPlayer*)gameMode->createPlayer(level);
        gameMode->initPlayer(player);
    }

    if (player) {
        player->input = inputHolder->getMoveInput();
    }

    if (levelRenderer != nullptr) levelRenderer->setLevel(level);
    if (particleEngine != nullptr) particleEngine->setLevel(level);

    gameMode->adjustPlayer(player);
    gui.onLevelGenerated();
#endif

    level->validateSpawn();
    level->loadPlayer(player, true);
    // if we are client side, we trust the server to have given us a correct position
    if (player && !level->isClientSide) {
        player->resetPos(false);
    }

    this->cameraTargetPlayer = player;

    if (netCallback) {
        netCallback->levelGenerated(level);
    }

#if defined(PLATFORM_DESKTOP)
    if (_commandServer) {
        delete _commandServer;
    }
    _commandServer = new CommandServer(this);
    _commandServer->init(static_cast<short>(commandPort));
#endif

    // Hack to (hopefully) get the players to show (note: in LevelListener
    // instead, since adding yourself always generates a entityAdded)
    //EntityRenderDispatcher::getInstance()->onGraphicsReset();
    _hasSignaledGeneratingLevelFinished = true;
}

Player* Minecraft::respawnPlayer(int playerId) {
    for (unsigned int i = 0; i < level->players.size(); ++i) {
        if (level->players[i]->entityId == playerId) {
            resetPlayer(level->players[i]);
            return level->players[i];
        }
    }
    return nullptr;
}

void Minecraft::resetPlayer(Player* player) {
    level->validateSpawn();
    player->reset();

    Pos p;
    if (player->hasRespawnPosition()) {
        p = player->getRespawnPosition();
    } else {
        p = level->getSharedSpawnPos();
    }
    player->setPos((float)p.x + 0.5f, (float)p.y + 1.0f, (float)p.z + 0.5f);
    player->resetPos(true);
    player->stepAsideFrom(level->players);

    if (isCreativeMode()) player->inventory->clearInventoryWithDefault();
}

void Minecraft::respawnPlayer() {
    // RESET THE FRACKING PLAYER HERE
    //bool slowCheck = false;
    //for (int i = 0; i < level->entities.size(); ++i)
    //  if (level->entities[i] == player) slowCheck = true;
    //
    //LOGI("Has entity? {}, {}\n", static_cast<const void*>(level->getEntity(player->entityId)), slowCheck);

    resetPlayer(player);

    // tell server (or other client) that we re-spawned
    RespawnPacket packet(player);
    raknetInstance->send(packet);
}

void Minecraft::onGraphicsReset() {
#ifndef STANDALONE_SERVER
    textures->clear();

    font->onGraphicsReset();

    LightTexture::onGraphicsReset();
    if (levelRenderer) levelRenderer->onGraphicsReset();
    if (gameRenderer) gameRenderer->onGraphicsReset();

    EntityRenderDispatcher::getInstance()->onGraphicsReset();
    TileEntityRenderDispatcher::getInstance()->onGraphicsReset();
#endif
}

int Minecraft::getProgressStatusId() {
    return progressStageStatusId;
}

bool Minecraft::isLevelGenerated() {
    return level != nullptr && !isGeneratingLevel;
}

int Minecraft::getTicksThisFrame() const {
    return pause ? 0 : timer.ticks;
}

LevelStorageSource* Minecraft::getLevelSource() {
    return storageSource;
}

void Minecraft::audioEngineOn() {
#ifndef STANDALONE_SERVER
    soundEngine->enable(true);
#endif
}
void Minecraft::audioEngineOff() {
#ifndef STANDALONE_SERVER
    soundEngine->enable(false);
#endif
}

void Minecraft::setIsCreativeMode(bool isCreative) {
#ifdef CREATORMODE
    delete gameMode;
    gameMode = new CreatorMode(this);
    _isCreativeMode = true;
#else
    if (!gameMode || isCreative != _isCreativeMode) {
        delete gameMode;
        if (isCreative)
            gameMode = new CreativeMode(this);
        else
            gameMode = new SurvivalMode(this);
        _isCreativeMode = isCreative;
    }
#endif
    if (player) gameMode->initAbilities(player->abilities);
}

bool Minecraft::isCreativeMode() {
    return _isCreativeMode;
}

ICreator* Minecraft::getCreator() {
#ifdef CREATORMODE
    return ((CreatorMode*)gameMode)->getCreator();
#else
    return nullptr;
#endif
}

void Minecraft::optionUpdated(const Options::Option* option, bool value) {
#ifndef STANDALONE_SERVER
    if (option == &Options::Option::USE_TOUCHSCREEN) {
        // Only the mouse of the keyboard controls is locked to the window
        const bool inGame = mouseGrabbed;
        releaseMouse();
        _reloadInput();
        if (inGame) grabMouse();
        setSize(width, height);
    } else if (option == &Options::Option::LEFT_HANDED || option == &Options::Option::USE_TOUCH_JOYPAD) {
        setSize(width, height);
    } else if (option == &Options::Option::GRAPHICS && level) {
        levelRenderer->allChanged();
    }
#endif
    if (netCallback != nullptr && !isOnlineClient() && option == &Options::Option::SERVER_VISIBLE) {
        ServerSideNetworkHandler* ss = (ServerSideNetworkHandler*)netCallback;
        ss->allowIncomingConnections(value);
    }
    if (option == &Options::Option::SERVER_VISIBLE || option == &Options::Option::UPNP) updatePortForwarding();
}

void Minecraft::optionUpdated(const Options::Option* option, float value) {
#ifndef STANDALONE_SERVER
    if (option == &Options::Option::PIXELS_PER_MILLIMETER || option == &Options::Option::DPAD_SCALE) {
        setSize(width, height);
    }
#endif
}

void Minecraft::optionUpdated(const Options::Option* option, int value) {
#ifndef STANDALONE_SERVER
    if (option == &Options::Option::GUI_SIZE) setSize(width, height);
#endif
}
