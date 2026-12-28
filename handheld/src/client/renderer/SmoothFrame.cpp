#include "SmoothFrame.h"

#include <algorithm>

namespace {

constexpr int MaxSamples = 4;

bool isSupported() {
#ifdef OPENGL_ES
    int version = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &version);
    return glGetError() == GL_NO_ERROR && version >= 3;
#else
    return GLEW_VERSION_3_0 || GLEW_ARB_framebuffer_object;
#endif
}

void attach(GLuint buffer, int samples, GLenum format, GLenum attachment, int width, int height) {
    glBindRenderbuffer(GL_RENDERBUFFER, buffer);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, format, width, height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, attachment, GL_RENDERBUFFER, buffer);
}

} // namespace

bool SmoothFrame::begin(int newWidth, int newHeight) {
    if (width != newWidth || height != newHeight) {
        clear();
        isRefused = !make(newWidth, newHeight);
        if (isRefused) clear();
        width = newWidth;
        height = newHeight;
    }
    if (isRefused) return false;
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    return true;
}

void SmoothFrame::end() {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, framebuffer);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
#ifdef OPENGL_ES
    // Phones then do not keep what nobody reads
    constexpr GLenum Attachments[] = {GL_COLOR_ATTACHMENT0, GL_DEPTH_STENCIL_ATTACHMENT};
    glInvalidateFramebuffer(GL_READ_FRAMEBUFFER, 2, Attachments);
#endif
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void SmoothFrame::clear() {
    if (framebuffer != 0) {
        glDeleteFramebuffers(1, &framebuffer);
        glDeleteRenderbuffers(NumBuffers, buffers);
    }
    framebuffer = 0;
    width = height = 0;
}

bool SmoothFrame::make(int width, int height) {
    if (!isSupported()) return false;
    GLint samples = 0, alphaBits = 0;
    glGetIntegerv(GL_MAX_SAMPLES, &samples);
    // The colors of the window must be of the same kind
    glGetIntegerv(GL_ALPHA_BITS, &alphaBits);
    samples = (std::min)(samples, MaxSamples);
    if (samples < 2) return false;

    glGenFramebuffers(1, &framebuffer);
    glGenRenderbuffers(NumBuffers, buffers);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    attach(buffers[0], samples, alphaBits > 0 ? GL_RGBA8 : GL_RGB8, GL_COLOR_ATTACHMENT0, width, height);
    attach(buffers[1], samples, GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL_ATTACHMENT, width, height);
    const bool isComplete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return isComplete;
}
