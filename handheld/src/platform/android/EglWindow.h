#pragma once

#include <EGL/egl.h>
#include <android/native_window.h>

// The drawing surface of the Android window and the OpenGL context. The window can go away and come back while
// the context lives on
class EglWindow
{
public:
    EglWindow() = default;
    ~EglWindow();
    EglWindow(const EglWindow&) = delete;
    EglWindow& operator=(const EglWindow&) = delete;

    bool attach(ANativeWindow* window);
    // Keeps the context
    void detach();
    void release();

    bool hasContext() const { return context != EGL_NO_CONTEXT; }
    bool isAttached() const { return surface != EGL_NO_SURFACE; }
    bool getSize(int& width, int& height) const;
    bool swapBuffers();

private:
    bool initialize();
    bool createContext(EGLint version, EGLint renderableType);

    EGLDisplay display = EGL_NO_DISPLAY;
    EGLConfig config = nullptr;
    EGLContext context = EGL_NO_CONTEXT;
    EGLSurface surface = EGL_NO_SURFACE;
};
