#include <winsock2.h>
#include <windows.h>
#include <windowsx.h>
#include <process.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <GL/glew.h>
#include <GL/wglew.h>
#include <png.h>
#include "platform/input/Mouse.h"
#include "platform/input/Multitouch.h"
#include "platform/WindowState.h"
#include "util/Mth.h"
#include "util/Profiler.h"
#include "AppPlatform_win32.h"
#include "App.h"

static App* g_app = nullptr;
static volatile bool g_running = true;
static HWND g_hwnd = nullptr;
static HDC g_hdc = nullptr;
static int g_modalLoops = 0;
static bool g_mouseGrabbed = false;
static bool g_windowActive = false;
static short g_centerX = 0;
static short g_centerY = 0;
static volatile LONG g_rawDeltaX = 0;
static volatile LONG g_rawDeltaY = 0;
static int g_savedMouseX = 0;
static int g_savedMouseY = 0;
static HICON g_windowIcon = nullptr;
static bool g_isFullscreen = false;
static WINDOWPLACEMENT g_windowPlacement = {sizeof(g_windowPlacement)};
static DWORD g_windowedStyle = 0;
static DWORD g_windowedExStyle = 0;

static void lockCursor();
static void runFrame(bool modalLoop);

static const char* getWindowTitle() {
#ifdef DEBUG
    return "Minecraft PE: Pewiku, v0.6.1-dev";
#else
    return "Minecraft PE: Pewiku, v0.6.1";
#endif
}

static std::string getExecutableDirectory() {
    char modulePath[MAX_PATH] = {0};
    const DWORD modulePathLength = GetModuleFileNameA(nullptr, modulePath, MAX_PATH);
    if (modulePathLength > 0 && modulePathLength < MAX_PATH) {
        std::string executablePath(modulePath, modulePathLength);
        const size_t slashPos = executablePath.find_last_of("\\/");
        if (slashPos != std::string::npos) {
            return executablePath.substr(0, slashPos);
        }
    }
    return ".";
}

static bool loadPngRgba(const char* path, std::vector<unsigned char>& pixels, int& width, int& height) {
    FILE* fp = fopen(path, "rb");
    if (!fp) {
        return false;
    }

    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (!png) {
        fclose(fp);
        return false;
    }

    png_infop info = png_create_info_struct(png);
    if (!info) {
        png_destroy_read_struct(&png, nullptr, nullptr);
        fclose(fp);
        return false;
    }

    if (setjmp(png_jmpbuf(png))) {
        png_destroy_read_struct(&png, &info, nullptr);
        fclose(fp);
        return false;
    }

    png_init_io(png, fp);
    png_read_info(png, info);

    width = (int)png_get_image_width(png, info);
    height = (int)png_get_image_height(png, info);
    png_byte colorType = png_get_color_type(png, info);
    png_byte bitDepth = png_get_bit_depth(png, info);

    if (bitDepth == 16) png_set_strip_16(png);
    if (colorType == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(png);
    if (colorType == PNG_COLOR_TYPE_GRAY && bitDepth < 8) png_set_expand_gray_1_2_4_to_8(png);
    if (png_get_valid(png, info, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(png);
    if (colorType == PNG_COLOR_TYPE_RGB || colorType == PNG_COLOR_TYPE_GRAY || colorType == PNG_COLOR_TYPE_PALETTE)
        png_set_filler(png, 0xFF, PNG_FILLER_AFTER);
    if (colorType == PNG_COLOR_TYPE_GRAY || colorType == PNG_COLOR_TYPE_GRAY_ALPHA) png_set_gray_to_rgb(png);

    png_read_update_info(png, info);

    pixels.resize((size_t)width * (size_t)height * 4);
    std::vector<png_bytep> rows((size_t)height);
    for (int y = 0; y < height; ++y) {
        rows[(size_t)y] = pixels.data() + (size_t)y * (size_t)width * 4;
    }

    png_read_image(png, rows.data());
    png_destroy_read_struct(&png, &info, nullptr);
    fclose(fp);
    return true;
}

static HICON createIconFromRgba(const std::vector<unsigned char>& pixels, int width, int height) {
    BITMAPV5HEADER bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.bV5Size = sizeof(bi);
    bi.bV5Width = width;
    bi.bV5Height = -height;
    bi.bV5Planes = 1;
    bi.bV5BitCount = 32;
    bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask = 0x00FF0000;
    bi.bV5GreenMask = 0x0000FF00;
    bi.bV5BlueMask = 0x000000FF;
    bi.bV5AlphaMask = 0xFF000000;

    void* dibPixels = nullptr;
    HDC hdc = GetDC(nullptr);
    HBITMAP colorBitmap = CreateDIBSection(hdc, (BITMAPINFO*)&bi, DIB_RGB_COLORS, &dibPixels, nullptr, 0);
    ReleaseDC(nullptr, hdc);
    if (!colorBitmap || !dibPixels) {
        if (colorBitmap) DeleteObject(colorBitmap);
        return nullptr;
    }

    unsigned char* dst = reinterpret_cast<unsigned char*>(dibPixels);
    for (int i = 0; i < width * height; ++i) {
        dst[i * 4 + 0] = pixels[(size_t)i * 4 + 2];
        dst[i * 4 + 1] = pixels[(size_t)i * 4 + 1];
        dst[i * 4 + 2] = pixels[(size_t)i * 4 + 0];
        dst[i * 4 + 3] = pixels[(size_t)i * 4 + 3];
    }

    HBITMAP maskBitmap = CreateBitmap(width, height, 1, 1, nullptr);
    if (!maskBitmap) {
        DeleteObject(colorBitmap);
        return nullptr;
    }

    ICONINFO iconInfo;
    ZeroMemory(&iconInfo, sizeof(iconInfo));
    iconInfo.fIcon = TRUE;
    iconInfo.hbmColor = colorBitmap;
    iconInfo.hbmMask = maskBitmap;

    HICON icon = CreateIconIndirect(&iconInfo);
    DeleteObject(colorBitmap);
    DeleteObject(maskBitmap);
    return icon;
}

static HICON loadWindowIcon() {
    const std::string executableDirectory = getExecutableDirectory();
    const char* relativeCandidates[] = {"icon.png"};

    for (size_t i = 0; i < sizeof(relativeCandidates) / sizeof(relativeCandidates[0]); ++i) {
        std::string path = executableDirectory + "\\" + relativeCandidates[i];
        std::vector<unsigned char> pixels;
        int width = 0;
        int height = 0;
        if (loadPngRgba(path.c_str(), pixels, width, height)) {
            HICON icon = createIconFromRgba(pixels, width, height);
            if (icon) {
                return icon;
            }
        }
    }

    HICON fallback = LoadIcon(nullptr, IDI_APPLICATION);
    return fallback ? CopyIcon(fallback) : nullptr;
}

static void toggleFullscreen(HWND hwnd) {
    if (!hwnd) {
        return;
    }

    if (!g_isFullscreen) {
        g_windowedStyle = (DWORD)GetWindowLongPtr(hwnd, GWL_STYLE);
        g_windowedExStyle = (DWORD)GetWindowLongPtr(hwnd, GWL_EXSTYLE);
        g_windowPlacement.length = sizeof(g_windowPlacement);
        GetWindowPlacement(hwnd, &g_windowPlacement);

        HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFO monitorInfo;
        monitorInfo.cbSize = sizeof(monitorInfo);
        GetMonitorInfo(monitor, &monitorInfo);

        SetWindowLongPtr(hwnd, GWL_STYLE, g_windowedStyle & ~WS_OVERLAPPEDWINDOW);
        SetWindowLongPtr(hwnd, GWL_EXSTYLE, g_windowedExStyle & ~(WS_EX_WINDOWEDGE | WS_EX_APPWINDOW));
        SetWindowPos(
            hwnd, HWND_TOP, monitorInfo.rcMonitor.left, monitorInfo.rcMonitor.top,
            monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left,
            monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top, SWP_FRAMECHANGED | SWP_NOOWNERZORDER
        );
        ShowWindow(hwnd, SW_MAXIMIZE);
        g_isFullscreen = true;
    } else {
        // The window leaves fullscreen maximized. With WS_MAXIMIZE from the saved style Windows would take it for
        // maximized already and keep the size of the monitor.
        SetWindowLongPtr(hwnd, GWL_STYLE, g_windowedStyle & ~WS_MAXIMIZE);
        SetWindowLongPtr(hwnd, GWL_EXSTYLE, g_windowedExStyle);
        ShowWindow(hwnd, SW_MAXIMIZE);
        g_windowPlacement.showCmd = SW_SHOWMAXIMIZED;
        SetWindowPlacement(hwnd, &g_windowPlacement);
        SetWindowPos(
            hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED
        );
        g_isFullscreen = false;
    }
}

static void openWindow(HWND hwnd, const WindowState& state) {
    WINDOWPLACEMENT placement = {sizeof(placement)};
    GetWindowPlacement(hwnd, &placement);
    if (state.hasPlace())
        placement.rcNormalPosition = {state.x, state.y, state.x + state.width, state.y + state.height};
    placement.showCmd = SW_HIDE;
    SetWindowPlacement(hwnd, &placement); // moves a window from a monitor that is gone to one that exists

    const UINT show = state.maximized ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL;
    if (state.fullscreen) {
        toggleFullscreen(hwnd);
        g_windowPlacement.showCmd = show;
    } else {
        ShowWindow(hwnd, show);
    }
}

static WindowState getWindowState(HWND hwnd) {
    WINDOWPLACEMENT placement = g_windowPlacement;
    if (!g_isFullscreen) GetWindowPlacement(hwnd, &placement);
    const RECT& rect = placement.rcNormalPosition;

    WindowState state;
    state.fullscreen = g_isFullscreen;
    state.maximized = placement.showCmd == SW_SHOWMAXIMIZED ||
                      (placement.showCmd == SW_SHOWMINIMIZED && (placement.flags & WPF_RESTORETOMAXIMIZED));
    state.x = rect.left;
    state.y = rect.top;
    state.width = rect.right - rect.left;
    state.height = rect.bottom - rect.top;
    return state;
}

#ifdef DEBUG
static void resizeWindow(HWND hWnd, int nWidth, int nHeight) {
    RECT rcClient, rcWindow;
    POINT ptDiff;
    GetClientRect(hWnd, &rcClient);
    GetWindowRect(hWnd, &rcWindow);
    ptDiff.x = (rcWindow.right - rcWindow.left) - rcClient.right;
    ptDiff.y = (rcWindow.bottom - rcWindow.top) - rcClient.bottom;
    MoveWindow(hWnd, rcWindow.left, rcWindow.top, nWidth + ptDiff.x, nHeight + ptDiff.y, TRUE);
}

static void toggleResolutions(HWND hwnd, int direction) {
    static int n = 0;
    static int sizes[][3] = {
        {854, 480, 1}, {800, 480, 1}, {480, 320, 1}, {1024, 768, 1}, {1280, 800, 1}, {1024, 580, 1},
    };
    static int count = sizeof(sizes) / sizeof(sizes[0]);
    n = (count + n + direction) % count;

    int* size = sizes[n];
    int k = size[2];

    resizeWindow(hwnd, k * size[0], k * size[1]);
}
#endif

inline constexpr UINT_PTR MODAL_FRAME_TIMER = 1;

// Moving, resizing, window menus and title bar buttons run their own message loops; a timer draws frames meanwhile
static void beginModalLoop(HWND hWnd) {
    if (g_modalLoops++ == 0) SetTimer(hWnd, MODAL_FRAME_TIMER, USER_TIMER_MINIMUM, nullptr);
}

static void endModalLoop(HWND hWnd) {
    if (g_modalLoops > 0 && --g_modalLoops == 0) KillTimer(hWnd, MODAL_FRAME_TIMER);
}

// While a button is held, the window also gets the movement and the release outside of it
static void feedButton(HWND hWnd, char button, char state, short x, short y) {
    Mouse::feed(button, state, x, y);
    if (button == MouseAction::ACTION_LEFT) Multitouch::feed(button, state, x, y, 0);

    const bool isHeld = Mouse::isButtonDown(MouseAction::ACTION_LEFT) || Mouse::isButtonDown(MouseAction::ACTION_RIGHT);
    if (isHeld != (GetCapture() == hWnd)) {
        if (isHeld)
            SetCapture(hWnd);
        else
            ReleaseCapture();
    }
}

// Another window gets the input now, and the releases too
static void releaseButtons(HWND hWnd) {
    for (char button : {MouseAction::ACTION_LEFT, MouseAction::ACTION_RIGHT})
        if (Mouse::isButtonDown(button)) feedButton(hWnd, button, MouseAction::DATA_UP, Mouse::getX(), Mouse::getY());
}

static void releaseKeys() {
    for (int key = 0; key < 256; ++key)
        if (Keyboard::isKeyDown(key)) Keyboard::feed((unsigned char)key, KeyboardAction::KEYUP);
}

LRESULT WINAPI windowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_NCLBUTTONDOWN: {
        // Without a mouse move, dragging the title bar starts only after ~500 ms
        if (wParam == HTCAPTION) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hWnd, &pt);
            PostMessage(hWnd, WM_MOUSEMOVE, 0, MAKELPARAM(pt.x, pt.y));
        }
        beginModalLoop(hWnd);
        LRESULT result = DefWindowProcW(hWnd, uMsg, wParam, lParam);
        endModalLoop(hWnd);
        return result;
    }

    case WM_ENTERSIZEMOVE:
    case WM_ENTERMENULOOP: beginModalLoop(hWnd); return 0;

    case WM_EXITSIZEMOVE:
    case WM_EXITMENULOOP: endModalLoop(hWnd); return 0;

    case WM_TIMER:
        if (wParam == MODAL_FRAME_TIMER) {
            if (g_running && g_app && !g_app->wantToQuit()) runFrame(true);
            return 0;
        }
        break;

    case WM_SYSCOMMAND:
        // no menu mode
        if ((wParam & 0xFFF0) == SC_KEYMENU) {
            return 0;
        }
        break;

    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
        if (wParam == VK_F10) {
            unsigned char key = Keyboard::KEY_F10;
            Keyboard::feed(key, uMsg == WM_SYSKEYDOWN ? 1 : 0);
            return 0;
        }
        break;

    case WM_KEYDOWN: {
        if (wParam == VK_F11) {
            if (!(lParam & (1L << 30))) toggleFullscreen(hWnd);
            return 0;
        }
#ifdef DEBUG
        if (wParam == VK_PRIOR) toggleResolutions(hWnd, -1);
        if (wParam == VK_NEXT) toggleResolutions(hWnd, +1);
#endif
        unsigned char key = (unsigned char)wParam;
        if (wParam >= VK_F1 && wParam <= VK_F12)
            key = static_cast<unsigned char>(Keyboard::KEY_F1 + (wParam - VK_F1));
        else if (wParam >= 'A' && wParam <= 'Z')
            key = static_cast<unsigned char>('a' + (wParam - 'A'));

        Keyboard::feed(key, 1);
        return 0;
    }
    case WM_KEYUP: {
        unsigned char key = (unsigned char)wParam;
        if (wParam >= VK_F1 && wParam <= VK_F12)
            key = static_cast<unsigned char>(Keyboard::KEY_F1 + (wParam - VK_F1));
        else if (wParam >= 'A' && wParam <= 'Z')
            key = static_cast<unsigned char>('a' + (wParam - 'A'));

        Keyboard::feed(key, 0);
        return 0;
    }
    case WM_CHAR: {
        if (wParam >= 32) {
            const wchar_t character = (wchar_t)wParam;
            char utf8[4];
            const int size = WideCharToMultiByte(CP_UTF8, 0, &character, 1, utf8, sizeof(utf8), nullptr, nullptr);
            for (int i = 0; i < size; ++i)
                Keyboard::feedText(utf8[i]);
        }
        return 0;
    }
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP: {
        const bool isLeft = uMsg == WM_LBUTTONDOWN || uMsg == WM_LBUTTONUP;
        const bool isDown = uMsg == WM_LBUTTONDOWN || uMsg == WM_RBUTTONDOWN;
        feedButton(
            hWnd, isLeft ? MouseAction::ACTION_LEFT : MouseAction::ACTION_RIGHT,
            isDown ? MouseAction::DATA_DOWN : MouseAction::DATA_UP, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)
        );
        return 0;
    }
    case WM_CAPTURECHANGED:
        if ((HWND)lParam != hWnd) releaseButtons(hWnd);
        return 0;

    case WM_ACTIVATE:
        g_windowActive = LOWORD(wParam) != WA_INACTIVE;
        if (!g_windowActive) {
            releaseButtons(hWnd);
            releaseKeys();
            ClipCursor(nullptr);
        } else if (g_mouseGrabbed) {
            lockCursor();
        }
        return 0;

    case WM_MOUSEMOVE: {
        if (!g_mouseGrabbed) {
            short x = static_cast<short>(GET_X_LPARAM(lParam));
            short y = static_cast<short>(GET_Y_LPARAM(lParam));
            Mouse::feed(MouseAction::ACTION_MOVE, 0, x, y, 0, 0);
            Multitouch::feed(MouseAction::ACTION_MOVE, 0, x, y, 0);
        }
        return 0;
    }

    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);

        POINT pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        ScreenToClient(hWnd, &pt);

        short x = g_mouseGrabbed ? Mouse::getX() : static_cast<short>(pt.x);
        short y = g_mouseGrabbed ? Mouse::getY() : static_cast<short>(pt.y);

        if (delta > 0) {
            Mouse::feed(3, 0, x, y, 0, 1);
        } else if (delta < 0) {
            Mouse::feed(3, 0, x, y, 0, -1);
        }
        return 0;
    }

    case WM_INPUT: {
        if (g_mouseGrabbed && g_windowActive) {
            RAWINPUT raw;
            UINT size = sizeof(raw);
            if (GetRawInputData((HRAWINPUT)lParam, RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) != (UINT)-1) {
                if (raw.header.dwType == RIM_TYPEMOUSE) {
                    InterlockedExchangeAdd(&g_rawDeltaX, raw.data.mouse.lLastX);
                    InterlockedExchangeAdd(&g_rawDeltaY, raw.data.mouse.lLastY);
                }
            }
        }
        return 0;
    }

    case WM_SIZE:
        if (g_app) {
            int width = GET_X_LPARAM(lParam);
            int height = GET_Y_LPARAM(lParam);
            if (wParam == SIZE_MINIMIZED || width <= 0 || height <= 0) return 0;

            g_app->setSize(width, height);

            if (g_mouseGrabbed && g_windowActive) lockCursor();
        }
        return 0;

    case WM_CLOSE: g_running = false; return 0;

    default: break;
    }
    return DefWindowProcW(hWnd, uMsg, wParam, lParam);
}

void platform(HWND* result, int width, int height) {
    WNDCLASSW wc;
    RECT wRect;
    HWND hwnd;
    HINSTANCE hInstance;
    const char* title = getWindowTitle();

    wRect.left = 0L;
    wRect.right = (long)width;
    wRect.top = 0L;
    wRect.bottom = (long)height;

    hInstance = GetModuleHandle(nullptr);
    if (!g_windowIcon) {
        g_windowIcon = loadWindowIcon();
    }

    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = (WNDPROC)windowProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = g_windowIcon;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszMenuName = nullptr;
    wc.lpszClassName = L"OGLES";

    RegisterClassW(&wc);

    AdjustWindowRectEx(&wRect, WS_OVERLAPPEDWINDOW, FALSE, WS_EX_APPWINDOW | WS_EX_WINDOWEDGE);

    hwnd = CreateWindowExW(
        WS_EX_APPWINDOW | WS_EX_WINDOWEDGE, L"OGLES", L"", WS_OVERLAPPEDWINDOW | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, wRect.right - wRect.left, wRect.bottom - wRect.top, nullptr, nullptr, hInstance,
        nullptr
    );
    if (hwnd) SetWindowTextA(hwnd, title);
    if (hwnd && g_windowIcon) {
        SendMessage(hwnd, WM_SETICON, ICON_BIG, (LPARAM)g_windowIcon);
        SendMessage(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)g_windowIcon);
    }
    *result = hwnd;
}

// Keeps the cursor in the middle of the window
static void lockCursor() {
    RECT rect;
    GetClientRect(g_hwnd, &rect);
    g_centerX = static_cast<short>((rect.right - rect.left) / 2);
    g_centerY = static_cast<short>((rect.bottom - rect.top) / 2);

    MapWindowPoints(g_hwnd, nullptr, (LPPOINT)&rect, 2);
    ClipCursor(&rect);

    POINT pt = {g_centerX, g_centerY};
    ClientToScreen(g_hwnd, &pt);
    Mouse::feed(MouseAction::ACTION_MOVE, 0, g_centerX, g_centerY, 0, 0);
    Multitouch::feed(MouseAction::ACTION_MOVE, 0, g_centerX, g_centerY, 0);
    SetCursorPos(pt.x, pt.y);

    InterlockedExchange(&g_rawDeltaX, 0);
    InterlockedExchange(&g_rawDeltaY, 0);
}

void platform_setMouseGrabbed(bool grab) {
    if (grab == g_mouseGrabbed) return;
    g_mouseGrabbed = grab;
    if (!g_hwnd) return;

    if (grab) {
        POINT saved;
        GetCursorPos(&saved);
        g_savedMouseX = saved.x;
        g_savedMouseY = saved.y;

        if (g_windowActive) lockCursor();
        while (ShowCursor(FALSE) >= 0)
            ;
    } else {
        // In another window the cursor is not ours to move
        if (g_windowActive) {
            ClipCursor(nullptr);

            POINT pt;
            pt.x = g_savedMouseX;
            pt.y = g_savedMouseY;
            ScreenToClient(g_hwnd, &pt);
            const short x = static_cast<short>(pt.x);
            const short y = static_cast<short>(pt.y);
            Mouse::feed(MouseAction::ACTION_MOVE, 0, x, y, 0, 0);
            Multitouch::feed(MouseAction::ACTION_MOVE, 0, x, y, 0);
            SetCursorPos(g_savedMouseX, g_savedMouseY);
        }
        while (ShowCursor(TRUE) < 0)
            ;
    }
}

void processMouseInput() {
    if (g_mouseGrabbed && g_windowActive) {
        LONG dx = InterlockedExchange(&g_rawDeltaX, 0);
        LONG dy = InterlockedExchange(&g_rawDeltaY, 0);

        if (dx != 0 || dy != 0) {
            Mouse::feed(
                MouseAction::ACTION_MOVE, 0, g_centerX, g_centerY, static_cast<short>(dx), static_cast<short>(dy)
            );
            Multitouch::feed(MouseAction::ACTION_MOVE, 0, g_centerX, g_centerY, 0);
        }

        POINT pt = {g_centerX, g_centerY};
        ClientToScreen(g_hwnd, &pt);
        SetCursorPos(pt.x, pt.y);
    }
}

static void runFrame(bool modalLoop) {
    // Moving or resizing the window needs the cursor, so a grabbed mouse is not recentred then
    if (!modalLoop) processMouseInput();
    Multitouch::commit();
    g_app->update();
    PROFILE_ZONE("swap buffers");
    SwapBuffers(g_hdc);
}

int main(void) {
    SetProcessDPIAware();
    AppContext appContext;
    MSG sMessage;

#ifndef STANDALONE_SERVER

    HWND hwnd;
    g_running = true;

    AppPlatform_win32* platformWin32 = new AppPlatform_win32();
    appContext.platform = platformWin32;
    platform(&hwnd, appContext.platform->getScreenWidth(), appContext.platform->getScreenHeight());
    g_hwnd = hwnd;
    const std::string executableDirectory = getExecutableDirectory();
    const bool remembersWindow = !platformWin32->hasFixedWindowSize();
    WindowState windowState;
    if (remembersWindow)
        windowState.load(executableDirectory);
    else
        windowState.fullscreen = false;
    openWindow(hwnd, windowState);
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);

    ShowCursor(TRUE);
    // The menu must not take the first report of the cursor for a movement
    POINT cursor;
    GetCursorPos(&cursor);
    ScreenToClient(hwnd, &cursor);
    Mouse::feed(MouseAction::ACTION_MOVE, 0, (short)cursor.x, (short)cursor.y);

    RAWINPUTDEVICE rid;
    rid.usUsagePage = 0x01;
    rid.usUsage = 0x02;
    rid.dwFlags = RIDEV_INPUTSINK;
    rid.hwndTarget = hwnd;
    if (!RegisterRawInputDevices(&rid, 1, sizeof(rid))) {
        LOGE("Failed to register raw input: {}\n", GetLastError());
    }

    HDC hdc = GetDC(hwnd);
    g_hdc = hdc;
    const PIXELFORMATDESCRIPTOR pfd = {
        .nSize = sizeof(PIXELFORMATDESCRIPTOR),
        .nVersion = 1,
        .dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
        .iPixelType = PFD_TYPE_RGBA,
        .cColorBits = 32,
        .cDepthBits = 24,
        .cStencilBits = 8,
        .iLayerType = PFD_MAIN_PLANE,
    };
    int pf = ChoosePixelFormat(hdc, &pfd);
    SetPixelFormat(hdc, pf, &pfd);
    HGLRC hglrc = wglCreateContext(hdc);
    wglMakeCurrent(hdc, hglrc);

    glewExperimental = GL_TRUE;
    glInit();
    // Without VSync a fullscreen picture is torn
    if (WGLEW_EXT_swap_control) wglSwapIntervalEXT(1);

#endif
    App* app = new MAIN_CLASS();

    g_app = app;
    ((MAIN_CLASS*)g_app)->externalStoragePath = executableDirectory;
    ((MAIN_CLASS*)g_app)->externalCacheStoragePath = executableDirectory;
    g_app->init(appContext);
    RECT client = {0, 0, appContext.platform->getScreenWidth(), appContext.platform->getScreenHeight()};
    if (!IsIconic(hwnd)) GetClientRect(hwnd, &client);
    g_app->setSize(client.right, client.bottom);

    while (g_running && !app->wantToQuit()) {
        while (PeekMessageW(&sMessage, nullptr, 0, 0, PM_REMOVE) > 0) {
            if (sMessage.message == WM_QUIT) {
                g_running = false;
                break;
            }
            TranslateMessage(&sMessage);
            DispatchMessageW(&sMessage);
        }

        runFrame(false);
    }

    if (remembersWindow) getWindowState(hwnd).save(executableDirectory);
    ShowWindow(hwnd, SW_HIDE);

    delete app;
    appContext.platform->finish();
    delete appContext.platform;

#ifndef STANDALONE_SERVER
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(hglrc);
    ReleaseDC(hwnd, hdc);
    if (g_windowIcon) {
        DestroyIcon(g_windowIcon);
        g_windowIcon = nullptr;
    }
#endif

    return 0;
}
