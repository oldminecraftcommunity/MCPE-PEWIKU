#pragma once

#include <GLES3/gl3.h>

// The part of the OpenGL 1 pipeline that the game uses, on the shaders of OpenGL ES 2 and 3. Buffers, textures,
// depth, blending and stencil go straight to the driver.

enum : GLenum {
    GL_ALPHA_TEST = 0x0BC0,

    GL_MODELVIEW = 0x1700,
    GL_PROJECTION = 0x1701,

    GL_VERTEX_ARRAY = 0x8074,
    GL_NORMAL_ARRAY = 0x8075,
    GL_COLOR_ARRAY = 0x8076,
    GL_TEXTURE_COORD_ARRAY = 0x8078,

    GL_FLAT = 0x1D00,
    GL_SMOOTH = 0x1D01,

    GL_FOG = 0x0B60,
    GL_FOG_DENSITY = 0x0B62,
    GL_FOG_START = 0x0B63,
    GL_FOG_END = 0x0B64,
    GL_FOG_MODE = 0x0B65,
    GL_FOG_COLOR = 0x0B66,
    GL_EXP = 0x0800,

    GL_LIGHTING = 0x0B50,
    GL_LIGHT_MODEL_TWO_SIDE = 0x0B52,
    GL_LIGHT_MODEL_AMBIENT = 0x0B53,
    GL_COLOR_MATERIAL = 0x0B57,
    GL_NORMALIZE = 0x0BA1,
    GL_LIGHT0 = 0x4000,
    GL_AMBIENT = 0x1200,
    GL_DIFFUSE = 0x1201,
    GL_SPECULAR = 0x1202,
    GL_POSITION = 0x1203,

    GL_PERSPECTIVE_CORRECTION_HINT = 0x0C50
};

namespace FixedFunction {
// For a new context
bool initialize();

void enable(GLenum capability);
void disable(GLenum capability);
GLboolean isEnabled(GLenum capability);
void activeTexture(GLenum unit);
void hint(GLenum target, GLenum mode);
void drawArrays(GLenum mode, GLint first, GLsizei count);
void drawElements(GLenum mode, GLsizei count, GLenum type, const GLvoid* indices);

// Fog by horizontal distance from the camera in place of GL_FOG. Call with the camera's matrix as the modelview.
// The colours are those of SkyColors. With fadeAlpha, alpha goes to zero by the density too.
void beginRadialFog(float start, float end, const GLfloat* haze, const GLfloat* sunHaze, float sunSide, bool fadeAlpha);
void endRadialFog();
// Until the fog begins anew or ends, see RadialFog::mirror. height: in shares of the end distance
void setFogMirror(float height);

// HeldLight::Lamps for the vertices with light that come next: x, y, z and the light of each
void setHeldLamps(const GLfloat* lamps);
// See ChunkShader
void setSmoothPixels(bool isOn);
// See CloudShades: its map is in unit 3
void setCloudShades(float x, float z, float strength);
} // namespace FixedFunction

// The driver has these functions too, but does not know the states above
#define glEnable FixedFunction::enable
#define glDisable FixedFunction::disable
#define glIsEnabled FixedFunction::isEnabled
#define glActiveTexture FixedFunction::activeTexture
#define glHint FixedFunction::hint
#define glDrawArrays FixedFunction::drawArrays
#define glDrawElements FixedFunction::drawElements

void glMatrixMode(GLenum mode);
void glLoadIdentity();
void glLoadMatrixf(const GLfloat* data);
void glMultMatrixf(const GLfloat* data);
void glPushMatrix();
void glPopMatrix();
void glTranslatef(GLfloat x, GLfloat y, GLfloat z);
void glScalef(GLfloat x, GLfloat y, GLfloat z);
void glRotatef(GLfloat degrees, GLfloat x, GLfloat y, GLfloat z);
void glOrthof(GLfloat left, GLfloat right, GLfloat bottom, GLfloat top, GLfloat zNear, GLfloat zFar);

void glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
void glNormal3f(GLfloat x, GLfloat y, GLfloat z);
void glShadeModel(GLenum mode);
// Only GL_GREATER
void glAlphaFunc(GLenum function, GLfloat reference);

void glFogf(GLenum parameter, GLfloat value);
void glFogx(GLenum parameter, GLint value);
void glFogfv(GLenum parameter, const GLfloat* values);

// Lights are grey, come from a direction and light both sides of a face
void glLightfv(GLenum light, GLenum parameter, const GLfloat* values);
void glLightModelf(GLenum parameter, GLfloat value);
void glLightModelfv(GLenum parameter, const GLfloat* values);

void glClientActiveTexture(GLenum unit);
void glEnableClientState(GLenum array);
void glDisableClientState(GLenum array);
void glVertexPointer(GLint size, GLenum type, GLsizei stride, const GLvoid* pointer);
void glTexCoordPointer(GLint size, GLenum type, GLsizei stride, const GLvoid* pointer);
void glColorPointer(GLint size, GLenum type, GLsizei stride, const GLvoid* pointer);
void glNormalPointer(GLenum type, GLsizei stride, const GLvoid* pointer);
