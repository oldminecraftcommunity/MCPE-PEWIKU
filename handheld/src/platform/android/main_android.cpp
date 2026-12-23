#include "AndroidInput.h"
#include "AndroidPlatform.h"
#include "EglWindow.h"
#include "../CThread.h"
#include "../../NinecraftApp.h"
#include "../../client/gui/Screen.h"
#include "../../client/renderer/LightTexture.h"
#include "../../client/renderer/gles.h"
#include "../../world/level/Level.h"
#include "../../world/level/chunk/ChunkSource.h"

#include <android/choreographer.h>
#include <game-activity/native_app_glue/android_native_app_glue.h>

#include <memory>

// There is no cursor to capture
void platform_setMouseGrabbed(bool) {}

namespace {

// An activity with its game. Android can destroy it and start another one in the same process
class AndroidGame
{
public:
    explicit AndroidGame(android_app& app);
    ~AndroidGame();
    AndroidGame(const AndroidGame&) = delete;
    AndroidGame& operator=(const AndroidGame&) = delete;

    // Until Android destroys the activity
    void run();

private:
    // Whether the game is on the screen and plays
    bool isActive() const { return game && isResumed && isFocused && window.isAttached() && !isFinishing; }

    void requestFrame();
    void drawFrame();
    void finish();

    void attachWindow();
    bool startGraphics(bool isNewContext);
    void updateSize();

    void onCommand(int32_t command);
    void onKey(const GameActivityKeyEvent& event);
    void readInput();
    void saveGame();

    android_app& app;
    AndroidPlatform platform;
    EglWindow window;
    AndroidInput input;
    std::unique_ptr<NinecraftApp> game;

    bool isResumed = false;
    bool isFocused = false;
    bool isFinishing = false;

    bool isFrameRequested = false;
    bool isFrameDue = false;
};

AndroidGame::AndroidGame(android_app& app) : app(app), platform(app) {
    app.userData = this;
    app.onAppCmd = [](android_app* app, int32_t command) {
        static_cast<AndroidGame*>(app->userData)->onCommand(command);
    };
    android_app_set_key_event_filter(&app, [](const GameActivityKeyEvent* event) {
        return AndroidInput::getKey(event->keyCode) != 0 || event->unicodeChar > 0;
    });
    GameActivity_setWindowFlags(app.activity, GAMEACTIVITY_FLAG_KEEP_SCREEN_ON, 0);
}

AndroidGame::~AndroidGame() {
    input.releaseAll();
    if (game) {
        // The world can still be in the middle of its generation
        delete game->generateLevelThread;
        game->generateLevelThread = nullptr;
        game->closeLevel(false);
    }
    app.userData = nullptr;
    app.onAppCmd = nullptr;
}

void AndroidGame::run() {
    while (!app.destroyRequested) {
        if (isActive() && !isFrameRequested && !isFrameDue) requestFrame();

        // Sleeps until the next event or frame
        void* data = nullptr;
        if (ALooper_pollOnce(isFrameDue ? 0 : -1, nullptr, nullptr, &data) == ALOOPER_POLL_ERROR) {
            LOGE("ALooper_pollOnce failed\n");
            break;
        }
        if (data) {
            auto* source = static_cast<android_poll_source*>(data);
            source->process(&app, source);
        }

        if (isFrameDue && !app.destroyRequested) {
            isFrameDue = false;
            if (isActive()) drawFrame();
        }
    }
}

void AndroidGame::requestFrame() {
    isFrameRequested = true;
    AChoreographer_postFrameCallback(
        AChoreographer_getInstance(),
        [](long, void* data) {
            auto& self = *static_cast<AndroidGame*>(data);
            self.isFrameRequested = false;
            self.isFrameDue = true;
        },
        this
    );
}

void AndroidGame::drawFrame() {
    readInput();
    if (game->wantToQuit()) {
        finish();
        return;
    }
    game->update();
    if (window.swapBuffers()) return;

    const EGLint error = eglGetError();
    LOGW("eglSwapBuffers: 0x{:x}\n", error);
    if (error == EGL_CONTEXT_LOST) {
        window.release();
        attachWindow();
    } else {
        window.detach();
    }
}

void AndroidGame::finish() {
    if (!isFinishing) GameActivity_finish(app.activity);
    isFinishing = true;
}

void AndroidGame::attachWindow() {
    bool isNewContext = !window.hasContext();
    bool isAttached = window.attach(app.window);
    if (!isAttached && eglGetError() == EGL_CONTEXT_LOST) {
        window.release();
        isNewContext = true;
        isAttached = window.attach(app.window);
    }
    if (!isAttached || !startGraphics(isNewContext)) {
        LOGE("No graphics, EGL error 0x{:x}\n", eglGetError());
        window.release();
        finish();
        return;
    }
    updateSize();
}

bool AndroidGame::startGraphics(bool isNewContext) {
    if (!isNewContext) return true;
    if (!FixedFunction::initialize()) return false;

    AppContext context;
    context.platform = &platform;
    if (game) {
        game->App::onGraphicsReset(context);
        return true;
    }
    // The name of the texture is static and outlives the previous activity with its context
    LightTexture::onGraphicsReset();
    game = std::make_unique<NinecraftApp>();
    game->externalStoragePath = app.activity->internalDataPath;
    game->externalCacheStoragePath = game->externalStoragePath;
    game->App::init(context);
    return true;
}

void AndroidGame::updateSize() {
    int width, height;
    if (game && window.getSize(width, height)) game->setSize(width, height);
}

void AndroidGame::onCommand(int32_t command) {
    const bool wasActive = isActive();
    switch (command) {
    case APP_CMD_INIT_WINDOW: attachWindow(); break;
    case APP_CMD_TERM_WINDOW: window.detach(); break;
    case APP_CMD_CONFIG_CHANGED:
    case APP_CMD_WINDOW_RESIZED:
    case APP_CMD_CONTENT_RECT_CHANGED:
    case APP_CMD_WINDOW_REDRAW_NEEDED: updateSize(); break;
    case APP_CMD_GAINED_FOCUS: isFocused = true; break;
    case APP_CMD_LOST_FOCUS: isFocused = false; break;
    case APP_CMD_RESUME: isResumed = true; break;
    case APP_CMD_PAUSE:
        isResumed = false;
        saveGame();
        break;
    case APP_CMD_EDITOR_ACTION:
        if (isActive() && platform.isKeyboardVisible()) AndroidInput::pressKey(Keyboard::KEY_RETURN);
        break;
    case APP_CMD_SOFTWARE_KB_VIS_CHANGED:
        if (game && game->screen && platform.isKeyboardVisible() && !app.softwareKeyboardVisible)
            game->screen->blurTextBox();
        break;
    }

    if (wasActive && !isActive()) {
        input.releaseAll();
        game->gameLostFocus();
        game->audioEngineOff();
    } else if (!wasActive && isActive()) {
        game->audioEngineOn();
    }
}

void AndroidGame::saveGame() {
    if (!game || !game->isLevelGenerated() || !game->player || game->level->isClientSide) return;
    game->pauseGame(true);
    game->level->saveGame();
    if (ChunkSource* chunks = game->level->getChunkSource()) chunks->saveAll(true);
}

void AndroidGame::onKey(const GameActivityKeyEvent& event) {
    const bool isDown = event.action == AKEY_EVENT_ACTION_DOWN;
    const int key = AndroidInput::getKey(event.keyCode);
    if (key == Keyboard::KEY_ESCAPE) {
        if (!isDown) game->handleBack(false);
        return;
    }
    if (key != 0) Keyboard::feed(key, isDown ? KeyboardAction::KEYDOWN : KeyboardAction::KEYUP);
    const bool isPrintable = event.unicodeChar >= 32 && event.unicodeChar < 127;
    if (isDown && isPrintable && platform.isKeyboardVisible()) Keyboard::feedText(static_cast<char>(event.unicodeChar));
}

void AndroidGame::readInput() {
    input.beginFrame();
    if (android_input_buffer* events = android_app_swap_input_buffers(&app)) {
        const bool isInWorld = game->player && !game->screen;
        for (uint64_t i = 0; i < events->motionEventsCount; ++i)
            input.feedMotion(events->motionEvents[i], isInWorld);
        for (uint64_t i = 0; i < events->keyEventsCount; ++i)
            onKey(events->keyEvents[i]);
        android_app_clear_motion_events(events);
        android_app_clear_key_events(events);
    }
    platform.readKeyboard();
}

} // namespace

extern "C" void android_main(android_app* app) {
    AndroidGame game(*app);
    game.run();
}
