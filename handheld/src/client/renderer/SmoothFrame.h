#pragma once

#include "gles.h"

// A picture of the world with several samples in each pixel, so that edges are smooth
class SmoothFrame
{
public:
    // What comes next is drawn into the frame. Returns false where that can't be done
    bool begin(int width, int height);
    // Puts the frame onto the window
    void end();

    void clear();

private:
    bool make(int width, int height);

    static constexpr int NumBuffers = 2;

    int width = 0, height = 0;
    GLuint framebuffer = 0;
    // Color, and depth with stencil
    GLuint buffers[NumBuffers] = {};
    bool isRefused = false;
};
