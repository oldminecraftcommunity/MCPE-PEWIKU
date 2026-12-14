#include "WorldSnapshot.h"
#include "GameRenderer.h"
#include "gles.h"
#include "../Minecraft.h"
#include "../../platform/PngFile.h"

namespace {

const int Size = 128;
// Each pixel of the picture is the mean of several drawn ones
const int Samples = 4;
const int DrawnSize = Size * Samples;

#ifndef OPENGL_ES
// A place to draw that does not depend on the window, which can be hidden or smaller
class OffscreenTarget {
public:
	OffscreenTarget() {
		glGenFramebuffers(1, &framebuffer);
		glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
		glGenRenderbuffers(2, buffers);
		attach(buffers[0], GL_RGB8, GL_COLOR_ATTACHMENT0);
		attach(buffers[1], GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL_ATTACHMENT);
	}
	~OffscreenTarget() {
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
						sum += drawn[((y * Samples + dy) * DrawnSize + x * Samples + dx) * 3 + channel];
				picture.pixels[((Size - 1 - y) * Size + x) * 3 + channel] = (unsigned char)(sum / (Samples * Samples));
			}
		}
	}
	return picture;
}

}

bool WorldSnapshot::take(Minecraft& minecraft, const std::string& path) {
#ifdef OPENGL_ES
	return false;
#else
	if (!GLEW_VERSION_3_0 && !GLEW_ARB_framebuffer_object) return false;

	OffscreenTarget target;
	if (!target.isComplete()) return false;
	minecraft.gameRenderer->renderPicture(DrawnSize, DrawnSize);

	std::vector<unsigned char> drawn(DrawnSize * DrawnSize * 3);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, DrawnSize, DrawnSize, GL_RGB, GL_UNSIGNED_BYTE, drawn.data());
	return PngFile::write(path, shrink(drawn));
#endif
}
