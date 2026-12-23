#include "WorldSnapshot.h"
#include "GameRenderer.h"
#include "gles.h"
#include "../Minecraft.h"
#include "../../platform/PngFile.h"

#ifdef ANDROID
#include <EGL/egl.h>
#endif

namespace {

const int Size = 128;
// Each pixel of the picture is the mean of several drawn ones
const int Samples = 4;
const int DrawnSize = Size * Samples;
// Red, green, blue and alpha: OpenGL ES reads no other pixels
const int Channels = 4;

#ifdef ANDROID
// The window: the next frame covers the picture before it is shown
class DrawTarget
{
public:
    static bool isSupported(const Minecraft& minecraft) {
        return eglGetCurrentSurface(EGL_DRAW) != EGL_NO_SURFACE && minecraft.width >= DrawnSize &&
               minecraft.height >= DrawnSize;
    }
    bool isComplete() const { return true; }
};
#else
// A place to draw that does not depend on the window, which can be hidden or smaller
class DrawTarget
{
public:
    static bool isSupported(const Minecraft&) { return GLEW_VERSION_3_0 || GLEW_ARB_framebuffer_object; }

    DrawTarget() {
        glGenFramebuffers(1, &framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glGenRenderbuffers(2, buffers);
        attach(buffers[0], GL_RGB8, GL_COLOR_ATTACHMENT0);
        attach(buffers[1], GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL_ATTACHMENT);
    }
    ~DrawTarget() {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glDeleteRenderbuffers(2, buffers);
        glDeleteFramebuffers(1, &framebuffer);
    }
    bool isComplete() const { return glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE; }

private:
    static void attach(GLuint buffer, GLenum format, GLenum attachment) {
        glBindRenderbuffer(GL_RENDERBUFFER, buffer);
        glRenderbufferStorage(GL_RENDERBUFFER, format, DrawnSize, DrawnSize);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, attachment, GL_RENDERBUFFER, buffer);
    }

    GLuint framebuffer;
    GLuint buffers[2];
};
#endif

// Also turns the rows over: GL returns them from the bottom
PngFile::Picture shrink(const std::vector<unsigned char>& drawn) {
    PngFile::Picture picture;
    picture.width = picture.height = Size;
    picture.pixels.resize(Size * Size * 3);
    for (int y = 0; y < Size; ++y) {
        for (int x = 0; x < Size; ++x) {
            for (int channel = 0; channel < 3; ++channel) {
                int sum = 0;
                for (int dy = 0; dy < Samples; ++dy)
                    for (int dx = 0; dx < Samples; ++dx)
                        sum += drawn[((y * Samples + dy) * DrawnSize + x * Samples + dx) * Channels + channel];
                picture.pixels[((Size - 1 - y) * Size + x) * 3 + channel] = (unsigned char)(sum / (Samples * Samples));
            }
        }
    }
    return picture;
}

} // namespace

bool WorldSnapshot::take(Minecraft& minecraft, const std::string& path) {
    if (!DrawTarget::isSupported(minecraft)) return false;
    DrawTarget target;
    if (!target.isComplete()) return false;
    minecraft.gameRenderer->renderPicture(DrawnSize, DrawnSize);

    std::vector<unsigned char> drawn(DrawnSize * DrawnSize * Channels);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, DrawnSize, DrawnSize, GL_RGBA, GL_UNSIGNED_BYTE, drawn.data());
    return PngFile::write(path, shrink(drawn));
}
