#ifndef NET_MINECRAFT_CLIENT__Minecraft_H__
#define NET_MINECRAFT_CLIENT__Minecraft_H__

#include "Options.h"
#ifndef STANDALONE_SERVER
#include "MouseHandler.h"
#endif
#include "Timer.h"
#include "player/input/ITurnInput.h"
#ifndef STANDALONE_SERVER
#include "gui/Gui.h"
#include "gui/screens/ScreenChooser.h"
#include "../network/ExternalServerFile.h"
#endif
//#include "../network/RakNetInstance.h"
#include "../world/phys/HitResult.h"

class User;
class Level;
class LocalPlayer;
class IInputHolder;
class Mob;
class Player;
class LevelRenderer;
class GameRenderer;
class ParticleEngine;
class Entity;
class GameMode;
class Textures;
class SoundEngine;
class Screen;
class Font;
class LevelStorageSource;
class BuildActionIntention;
class LevelSettings;
class IRakNetInstance;
class NetEventCallback;
class CommandServer;
class ClientId;
class PasswordPrompt;
class PortForwarding;
class WorldPlayers;
class WorldSettings;
struct ChatLine;
struct PingedCompatibleServer;
//class ExternalFileLevelStorageSource;

#include "../App.h"
#include "PixelCalc.h"
#include <atomic>
#include <memory>
#include <thread>
class AppPlatform;

class Minecraft : public App
{
protected:
    Minecraft();

public:
    ~Minecraft() override;

    void init() override;
    void setSize(int width, int height) override;
    void reloadOptions();

    bool useTouchscreen();
    bool supportNonTouchScreen();
    void grabMouse();
    void releaseMouse();
    // An open screen takes the input, the world behind it gets none
    bool isScreenCovering();

    void handleBuildAction(BuildActionIntention*);

    void toggleDimension() {}
    bool isCreativeMode();
    void setIsCreativeMode(bool isCreative);
    void setScreen(Screen*);

    virtual void selectLevel(const std::string& levelId, const std::string& levelName, const LevelSettings& settings);
    virtual void setLevel(Level* level, const std::string& message = "", LocalPlayer* forceInsertPlayer = nullptr);

    void generateLevel(const std::string& message, Level* level);
    LevelStorageSource* getLevelSource();

    bool isLookingForMultiplayer = false;
    void locateMultiplayer();
    void cancelLocateMultiplayer();
    bool joinMultiplayer(const PingedCompatibleServer& server);
    /// The server of the last joinMultiplayer(); null before the first one
    const PingedCompatibleServer* getJoinedServer() const { return joinedServer.get(); }
    /// @param accessFolder Where bans, operators and passwords are, empty for the folder of the world
    /// @return False when the port is busy
    bool hostMultiplayer(int port = 19132, int maxGuests = 4, const std::string& accessFolder = "");
    /// The world that is being played, for the host and for a guest. Null while there is none
    WorldSettings* getWorldSettings();
    WorldPlayers* getWorldPlayers();
    /// Null when this game is not a guest
    PasswordPrompt* getPasswordPrompt();
    /// Opens or closes the router's port to match the options while this game hosts
    void updatePortForwarding();
    /// Shows the text in the chat, the dedicated server writes it to the console
    void showMessage(const ChatLine& line);
    void showMessage(const std::string& text);
    Player* respawnPlayer(int playerId);
    void respawnPlayer();
    void resetPlayer(Player* player);
    void doActuallyRespawnPlayer();

    void update() override;

    void tick(int nTick, int maxTick);
    void tickInput();

    bool isOnlineClient();
    bool isOnline();
    void pauseGame(bool isBackPaused);
    void gameLostFocus();

    void prepareLevel(const std::string& message);
    /// For the end of the program: nothing that the generation of a world uses may be deleted before
    void waitForGeneration();

    void leaveGame(bool renameLevel = false);
    /// Ends the game and the connection without choosing the next screen; false while the level is generating
    bool closeLevel(bool save);
    /// The guest has no server any more: closes the world and shows the reason
    void onDisconnected(const std::string& reason);
    const ClientId& getClientId();

    int getProgressStatusId();

    // void onGraphicsLost() {}
    void onGraphicsReset() override;

    bool isLevelGenerated();

    // Game ticks run before the frame that is being drawn; none while paused
    int getTicksThisFrame() const;

    void audioEngineOn() override;
    void audioEngineOff() override;

    void onUpdatedClient(int major, int minor, int patch, int beta);
    void optionUpdated(const Options::Option* option, bool value);
    void optionUpdated(const Options::Option* option, float value);
    void optionUpdated(const Options::Option* option, int value);

protected:
    void _levelGenerated();
    // For the list of worlds. The level must still be there.
    void takeWorldSnapshot();

private:
    void showDisconnection();

    void handleMouseClick(int button);
    void handleMouseDown(int button, bool down);

    void _reloadInput();

public:
    int width = 1;
    int height = 1;

    // Vars that the platform is allowed to use in the future
    int commandPort = 4711;
    int reserved_d1 = 0, reserved_d2 = 0;
    float reserved_f1 = 0, reserved_f2 = 0;

    Options options;

    static bool useAmbientOcclusion;
    //static bool threadInterrupt;

    bool pause = false;

    LevelRenderer* levelRenderer = nullptr;
    GameRenderer* gameRenderer = nullptr;
    ParticleEngine* particleEngine = nullptr;
    SoundEngine* soundEngine = nullptr;

    GameMode* gameMode = nullptr;
#ifndef STANDALONE_SERVER
    Textures* textures = nullptr;
    ScreenChooser screenChooser;
    ExternalServerFile externalServers;
    Font* font = nullptr;
#endif
    IRakNetInstance* raknetInstance;
    NetEventCallback* netCallback = nullptr;
    std::unique_ptr<PortForwarding> portForwarding;

    int64_t lastTime = 0;
    int64_t lastTickTime = -1;
    float ticksSinceLastUpdate = 0;

    User* user = nullptr;
    Level* level = nullptr;

    LocalPlayer* player = nullptr;
    IInputHolder* inputHolder = nullptr;
    Mob* cameraTargetPlayer = nullptr;
#ifndef STANDALONE_SERVER
    Gui gui;
#endif
    Screen* screen = nullptr;
    // Seconds between the last two update() calls
    double deltaTime = 0;
    double lastUpdateTime;
#ifndef STANDALONE_SERVER
    MouseHandler mouseHandler;
#endif
    bool mouseGrabbed = false; // the player controls the world; with touch controls the cursor stays free
    // Off while CaptureMode drives the game
    bool mouseGrabAllowed = true;

    PixelCalc pixelCalc;
    PixelCalc pixelCalcUi;

    HitResult hitResult;
    std::atomic<int> progressStagePercentage = 0;

    // This field is initialized in main()
    // It sets the base path to where worlds can be written (sdcard on android)
    std::string externalStoragePath;
    std::string externalCacheStoragePath;

protected:
    Timer timer;
    // While it is true the level belongs to the thread of the generation
    std::atomic<bool> isGeneratingLevel = false;
    bool _hasSignaledGeneratingLevelFinished = true;

    LevelStorageSource* storageSource;
    bool _running = false;
    // Of the last hostMultiplayer()
    int hostPort, hostMaxGuests;

private:
    std::thread generationThread;
    std::atomic<int> progressStageStatusId = 0;

    int missTime = 0;
    int ticks = 0;
    bool screenMutex = false;
    bool hasScheduledScreen = false;
    Screen* scheduledScreen = nullptr;

    bool _supportsNonTouchscreen = false;

    bool _isCreativeMode;
    //int _respawnPlayerTicks;
    Player* _pendingRemovePlayer; // @attn @todo @fix: remove this shait and fix the respawn behaviour

    CommandServer* _commandServer = nullptr;

    // Waits for the next tick, the packets may still use the level
    std::string disconnectionReason;
    // Taken when the game joins a server
    std::unique_ptr<ClientId> clientId;
    std::unique_ptr<PingedCompatibleServer> joinedServer;
};

#endif /*NET_MINECRAFT_CLIENT__Minecraft_H__*/
