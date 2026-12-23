#ifndef MAIN_UNIX_H__
#define MAIN_UNIX_H__

// targets generic Linux desktops using SDL2 and Desktop OpenGL

#include "App.h"
#include "NinecraftApp.h"
#include "client/renderer/gles.h"
#include "platform/input/Keyboard.h"
#include "platform/input/Mouse.h"
#include "platform/input/Multitouch.h"
#include "platform/WindowState.h"
#include "util/Profiler.h"
#include "AppPlatform_unix.h"

#include <SDL2/SDL.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <png.h>
#include <string>
#include <unistd.h>
#include <vector>

static bool g_running_unix = true;
static bool g_mouseGrabbed = false;

SDL_Window* g_win = nullptr;
SDL_GLContext g_glContext = nullptr;
int g_winWidth = 848;
int g_winHeight = 480;

static int g_savedMouseX = 0, g_savedMouseY = 0;
static WindowState g_windowState;

static void updateWindowState() {
    const Uint32 flags = SDL_GetWindowFlags(g_win);
    g_windowState.fullscreen = (flags & SDL_WINDOW_FULLSCREEN) != 0;
    if (g_windowState.fullscreen) return;
    g_windowState.maximized = (flags & SDL_WINDOW_MAXIMIZED) != 0;
    if (g_windowState.maximized) return;
    SDL_GetWindowSize(g_win, &g_windowState.width, &g_windowState.height);
    // SDL reports the place without the frame, but a new window is placed by the corner of its frame
    int frameTop = 0, frameLeft = 0;
    SDL_GetWindowBordersSize(g_win, &frameTop, &frameLeft, nullptr, nullptr);
    SDL_GetWindowPosition(g_win, &g_windowState.x, &g_windowState.y);
    g_windowState.x -= frameLeft;
    g_windowState.y -= frameTop;
}

// False when the monitor of the window is gone
static bool isOnScreen(const WindowState& state) {
    const SDL_Rect window = {state.x, state.y, state.width, state.height};
    for (int i = 0; i < SDL_GetNumVideoDisplays(); ++i) {
        SDL_Rect display;
        if (SDL_GetDisplayBounds(i, &display) == 0 && SDL_HasIntersection(&window, &display)) return true;
    }
    return false;
}

static std::string getStoragePath() {
#ifdef LOCAL
    char* basePath = SDL_GetBasePath();
    std::string path = basePath && *basePath ? basePath : ".";
    SDL_free(basePath);
    if (path.back() == '/') path.pop_back();
    return path;
#else
    const char* homeDirectory = getenv("HOME");
    return std::string(homeDirectory && *homeDirectory ? homeDirectory : ".") + "/.pewiku/";
#endif
}

// A grabbed mouse stays in the middle of the window for the game
static void feedGrabbedMouse(int dx, int dy) {
    const short x = (short)(g_winWidth / 2);
    const short y = (short)(g_winHeight / 2);
    Mouse::feed(0, 0, x, y, (short)dx, (short)dy);
    Multitouch::feed(0, 0, x, y, 0);
}

void platform_setMouseGrabbed(bool grab) {
    if (!g_win) return;
    if (grab == g_mouseGrabbed) return;
    g_mouseGrabbed = grab;

    // In relative mode SDL hides the cursor, keeps it in the focused window and reports raw movement
    if (grab) {
        SDL_GetMouseState(&g_savedMouseX, &g_savedMouseY);
        SDL_SetRelativeMouseMode(SDL_TRUE);
        feedGrabbedMouse(0, 0);
    } else {
        SDL_SetRelativeMouseMode(SDL_FALSE);
        // In another window the cursor is not ours to move
        if (SDL_GetWindowFlags(g_win) & SDL_WINDOW_INPUT_FOCUS) {
            Mouse::feed(0, 0, (short)g_savedMouseX, (short)g_savedMouseY, 0, 0);
            Multitouch::feed(0, 0, (short)g_savedMouseX, (short)g_savedMouseY, 0);
            SDL_WarpMouseInWindow(g_win, g_savedMouseX, g_savedMouseY);
        }
    }
}

static unsigned char transformKey(SDL_Scancode scancode, SDL_Keycode sym) {
    if (scancode >= SDL_SCANCODE_F1 && scancode <= SDL_SCANCODE_F12)
        return Keyboard::KEY_F1 + (scancode - SDL_SCANCODE_F1);

    if (scancode >= SDL_SCANCODE_A && scancode <= SDL_SCANCODE_Z) return 'a' + (scancode - SDL_SCANCODE_A);
    if (scancode >= SDL_SCANCODE_1 && scancode <= SDL_SCANCODE_9) return '1' + (scancode - SDL_SCANCODE_1);
    if (scancode == SDL_SCANCODE_0) return '0';

    switch (sym) {
    case SDLK_ESCAPE: return 27;
    case SDLK_SPACE: return 32;
    case SDLK_RETURN: return 13;
    case SDLK_BACKSPACE: return 8;
    case SDLK_TAB: return 9;
    case SDLK_LSHIFT:
    case SDLK_RSHIFT: return Keyboard::KEY_LSHIFT;
    case SDLK_LCTRL:
    case SDLK_RCTRL: return Keyboard::KEY_LCTRL;
    case SDLK_UP: return 38;
    case SDLK_DOWN: return 40;
    case SDLK_LEFT: return 37;
    case SDLK_RIGHT: return 39;
    case SDLK_LALT:
    case SDLK_RALT: return 18;
    }
    return 0;
}

static void handleSDLEvent(SDL_Event& ev, App* app) {
    switch (ev.type) {
    case SDL_QUIT: g_running_unix = false; break;

    case SDL_WINDOWEVENT:
        if (ev.window.event == SDL_WINDOWEVENT_RESIZED || ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
            g_winWidth = ev.window.data1;
            g_winHeight = ev.window.data2;
            glViewport(0, 0, g_winWidth, g_winHeight);
            if (app) app->setSize(g_winWidth, g_winHeight);
        }
        break;

    case SDL_KEYDOWN:
    case SDL_KEYUP: {
        bool pressed = (ev.type == SDL_KEYDOWN);
        if (pressed && ev.key.keysym.sym == SDLK_F11) {
            updateWindowState();
            SDL_SetWindowFullscreen(g_win, g_windowState.fullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
            break;
        }
        unsigned char transformed = transformKey(ev.key.keysym.scancode, ev.key.keysym.sym);
        if (transformed) {
            Keyboard::feed(transformed, pressed ? KeyboardAction::KEYDOWN : KeyboardAction::KEYUP);
        }
        break;
    }

    case SDL_TEXTINPUT: {
        for (int i = 0; ev.text.text[i] != '\0'; ++i) {
            unsigned char ch = static_cast<unsigned char>(ev.text.text[i]);
            if (ch >= 32) Keyboard::feedText(ch);
        }
        break;
    }

    case SDL_MOUSEWHEEL: {
        if (ev.wheel.y > 0) {
            Mouse::feed(3, 0, Mouse::getX(), Mouse::getY(), 0, 1);
        } else if (ev.wheel.y < 0) {
            Mouse::feed(3, 0, Mouse::getX(), Mouse::getY(), 0, -1);
        }
        break;
    }

    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP: {
        int button = ev.button.button;
        int action = 0;
        if (button == SDL_BUTTON_LEFT)
            action = 1;
        else if (button == SDL_BUTTON_RIGHT)
            action = 2;

        if (action) {
            int state = (ev.type == SDL_MOUSEBUTTONDOWN) ? 1 : 0;
            Mouse::feed(action, state, Mouse::getX(), Mouse::getY());
            Multitouch::feed(action, state, Mouse::getX(), Mouse::getY(), 0);
        }
        break;
    }

    case SDL_MOUSEMOTION: {
        if (g_mouseGrabbed) {
            feedGrabbedMouse(ev.motion.xrel, ev.motion.yrel);
        } else {
            Mouse::feed(0, 0, (short)ev.motion.x, (short)ev.motion.y, 0, 0);
            Multitouch::feed(0, 0, (short)ev.motion.x, (short)ev.motion.y, 0);
        }
        break;
    }

    default: break;
    }
}

int main(int argc, char** argv) {
    if (argc > 0 && argv[0]) {
        std::string path = argv[0];
        std::size_t pos = path.find_last_of('/');
        if (pos != std::string::npos) {
            path = path.substr(0, pos);
            if (chdir(path.c_str()) != 0) LOGW("Couldn't open the folder {}\n", path);
        }
    }

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "Failed to initialize SDL: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

#ifdef DEBUG
    const char* title = "Minecraft PE: Pewiku, v0.6.1-dev";
#else
    const char* title = "Minecraft PE: Pewiku, v0.6.1";
#endif

    const std::string storagePath = getStoragePath();
    g_windowState.load(storagePath);
    int windowX = SDL_WINDOWPOS_CENTERED;
    int windowY = SDL_WINDOWPOS_CENTERED;
    if (g_windowState.hasPlace()) {
        g_winWidth = g_windowState.width;
        g_winHeight = g_windowState.height;
        if (isOnScreen(g_windowState)) {
            windowX = g_windowState.x;
            windowY = g_windowState.y;
        }
    }
    Uint32 windowFlags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_SHOWN;
    if (g_windowState.fullscreen) windowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    if (g_windowState.maximized) windowFlags |= SDL_WINDOW_MAXIMIZED;

    g_win = SDL_CreateWindow(title, windowX, windowY, g_winWidth, g_winHeight, windowFlags);

    if (!g_win) {
        fprintf(stderr, "Failed to create SDL window: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GetWindowSize(g_win, &g_winWidth, &g_winHeight);

    g_glContext = SDL_GL_CreateContext(g_win);
    if (!g_glContext) {
        fprintf(stderr, "Failed to create GL context: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_MakeCurrent(g_win, g_glContext);
    // SDL_GL_SetSwapInterval(0); // VSync OFF

#ifdef PLATFORM_DESKTOP
    SDL_ShowCursor(SDL_ENABLE);
#endif
    // The menu must not take the first report of the cursor for a movement
    int cursorX, cursorY, clientX, clientY;
    SDL_GetGlobalMouseState(&cursorX, &cursorY);
    SDL_GetWindowPosition(g_win, &clientX, &clientY);
    Mouse::feed(0, 0, (short)(cursorX - clientX), (short)(cursorY - clientY));

    glInit();

    AppContext appContext;

    AppPlatform_unix* platform = new AppPlatform_unix();
    appContext.platform = platform;

    App* app = new MAIN_CLASS();
    ((MAIN_CLASS*)app)->externalStoragePath = storagePath;
    ((MAIN_CLASS*)app)->externalCacheStoragePath = storagePath;

    app->init(appContext);
    app->setSize(g_winWidth, g_winHeight);

    SDL_StartTextInput();

    while (g_running_unix && !app->wantToQuit()) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            handleSDLEvent(ev, app);
        }
        Multitouch::commit();
        app->update();
        PROFILE_ZONE("swap buffers");
        SDL_GL_SwapWindow(g_win);
    }

    SDL_StopTextInput();
    updateWindowState();
    g_windowState.save(storagePath);

    delete app;
    platform->finish();
    delete platform;

    SDL_GL_DeleteContext(g_glContext);
    SDL_DestroyWindow(g_win);
    SDL_Quit();

    return 0;
}

#endif /*MAIN_UNIX_H__*/
