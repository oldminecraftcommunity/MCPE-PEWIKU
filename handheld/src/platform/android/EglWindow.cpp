#include "EglWindow.h"
#include "../../util/Profiler.h"

EglWindow::~EglWindow() {
    release();
}

bool EglWindow::attach(ANativeWindow* window) {
    detach();
    if (!window) return false;
    if (context == EGL_NO_CONTEXT && !initialize()) return false;
    surface = eglCreateWindowSurface(display, config, window, nullptr);
    if (surface == EGL_NO_SURFACE || !eglMakeCurrent(display, surface, surface, context)) return false;
    eglSwapInterval(display, 1);
    return true;
}

void EglWindow::detach() {
    if (surface == EGL_NO_SURFACE) return;
    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroySurface(display, surface);
    surface = EGL_NO_SURFACE;
}

void EglWindow::release() {
    detach();
    if (context != EGL_NO_CONTEXT) eglDestroyContext(display, context);
    if (display != EGL_NO_DISPLAY) eglTerminate(display);
    context = EGL_NO_CONTEXT;
    display = EGL_NO_DISPLAY;
}

bool EglWindow::getSize(int& width, int& height) const {
    return isAttached() && eglQuerySurface(display, surface, EGL_WIDTH, &width) &&
           eglQuerySurface(display, surface, EGL_HEIGHT, &height) && width > 0 && height > 0;
}

bool EglWindow::swapBuffers() {
    PROFILE_ZONE("swap buffers");
    return eglSwapBuffers(display, surface);
}

bool EglWindow::initialize() {
    display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY || !eglInitialize(display, nullptr, nullptr)) return false;
    return createContext(3, EGL_OPENGL_ES3_BIT) || createContext(2, EGL_OPENGL_ES2_BIT);
}

bool EglWindow::createContext(EGLint version, EGLint renderableType) {
    // clang-format off
    const EGLint wanted[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, renderableType,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_DEPTH_SIZE, 16,
        EGL_STENCIL_SIZE, 8,
        EGL_NONE
    };
    // clang-format on
    EGLint count = 0;
    if (!eglChooseConfig(display, wanted, &config, 1, &count) || count == 0) return false;
    const EGLint attributes[] = {EGL_CONTEXT_CLIENT_VERSION, version, EGL_NONE};
    context = eglCreateContext(display, config, EGL_NO_CONTEXT, attributes);
    return context != EGL_NO_CONTEXT;
}
