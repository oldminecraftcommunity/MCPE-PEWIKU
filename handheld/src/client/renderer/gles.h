#ifndef NET_MINECRAFT_CLIENT_RENDERER__gles_H__
#define NET_MINECRAFT_CLIENT_RENDERER__gles_H__

#include "../../platform/log.h"
#include "../Options.h"

#ifdef ANDROID
#define OPENGL_ES
#define GL_QUADS 0x0007
#include "FixedFunction.h"
#else
// Uglyness to fix redeclaration issues
#ifdef WIN32
#include <WinSock2.h>
#include <Windows.h>
#endif
#include <GL/glew.h>
#include <GL/gl.h>

#undef glFogx
#define glFogx(a, b) glFogi(a, b)
#undef glOrthof
#define glOrthof(a, b, c, d, e, f) glOrtho(a, b, c, d, e, f)
#endif

#define GLERR(x)                                                                                                       \
    do {                                                                                                               \
        const int errCode = glGetError();                                                                              \
        if (errCode != 0) LOGE("OpenGL ERROR @{}: #{} @ ({} : {})\n", x, errCode, __FILE__, __LINE__);                 \
    } while (0)

void anGenBuffers(GLsizei n, GLuint* buffer);

void glInit();
void gluPerspective(GLfloat fovy, GLfloat aspect, GLfloat zNear, GLfloat zFar);
int glhUnProjectf(
    float winx, float winy, float winz, float* modelview, float* projection, int* viewport, float* objectCoordinate
);

// Used for "debugging" (...). Obviously stupid dependency on Options (and ugly gl*2 calls).
#ifdef GLDEBUG
#define glTranslatef2(x, y, z)                                                                                         \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glTrans @ {}:{}: {},{},{}\n", __FILE__, __LINE__, x, y, z);                        \
        glTranslatef(x, y, z);                                                                                         \
        GLERR(0);                                                                                                      \
    } while (0)
#define glRotatef2(a, x, y, z)                                                                                         \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glRotat @ {}:{}: {},{},{},{}\n", __FILE__, __LINE__, a, x, y, z);                  \
        glRotatef(a, x, y, z);                                                                                         \
        GLERR(1);                                                                                                      \
    } while (0)
#define glScalef2(x, y, z)                                                                                             \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glScale @ {}:{}: {},{},{}\n", __FILE__, __LINE__, x, y, z);                        \
        glScalef(x, y, z);                                                                                             \
        GLERR(2);                                                                                                      \
    } while (0)
#define glPushMatrix2()                                                                                                \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glPushM @ {}:{}\n", __FILE__, __LINE__);                                           \
        glPushMatrix();                                                                                                \
        GLERR(3);                                                                                                      \
    } while (0)
#define glPopMatrix2()                                                                                                 \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glPopM  @ {}:{}\n", __FILE__, __LINE__);                                           \
        glPopMatrix();                                                                                                 \
        GLERR(4);                                                                                                      \
    } while (0)
#define glLoadIdentity2()                                                                                              \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glLoadI @ {}:{}\n", __FILE__, __LINE__);                                           \
        glLoadIdentity();                                                                                              \
        GLERR(5);                                                                                                      \
    } while (0)

#define glVertexPointer2(a, b, c, d)                                                                                   \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glVertexPtr @ {}:{} : {}\n", __FILE__, __LINE__, 0);                               \
        glVertexPointer(a, b, c, d);                                                                                   \
        GLERR(6);                                                                                                      \
    } while (0)
#define glColorPointer2(a, b, c, d)                                                                                    \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glColorPtr @ {}:{} : {}\n", __FILE__, __LINE__, 0);                                \
        glColorPointer(a, b, c, d);                                                                                    \
        GLERR(7);                                                                                                      \
    } while (0)
#define glTexCoordPointer2(a, b, c, d)                                                                                 \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glTexPtr @ {}:{} : {}\n", __FILE__, __LINE__, 0);                                  \
        glTexCoordPointer(a, b, c, d);                                                                                 \
        GLERR(8);                                                                                                      \
    } while (0)
#define glEnableClientState2(s)                                                                                        \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glEnableClient @ {}:{} : {}\n", __FILE__, __LINE__, 0);                            \
        glEnableClientState(s);                                                                                        \
        GLERR(9);                                                                                                      \
    } while (0)
#define glDisableClientState2(s)                                                                                       \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glDisableClient @ {}:{} : {}\n", __FILE__, __LINE__, 0);                           \
        glDisableClientState(s);                                                                                       \
        GLERR(10);                                                                                                     \
    } while (0)
#define glDrawArrays2(m, o, v)                                                                                         \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glDrawA @ {}:{} : {}\n", __FILE__, __LINE__, 0);                                   \
        glDrawArrays(m, o, v);                                                                                         \
        GLERR(11);                                                                                                     \
    } while (0)
#define glDrawElements2(m, n, t, i)                                                                                    \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glDrawE @ {}:{} : {}\n", __FILE__, __LINE__, 0);                                   \
        glDrawElements(m, n, t, i);                                                                                    \
        GLERR(22);                                                                                                     \
    } while (0)

#define glTexParameteri2(m, o, v)                                                                                      \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glTexParameteri @ {}:{} : {}\n", __FILE__, __LINE__, v);                           \
        glTexParameteri(m, o, v);                                                                                      \
        GLERR(12);                                                                                                     \
    } while (0)
#define glTexImage2D2(a, b, c, d, e, f, g, height, i)                                                                  \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glTexImage2D @ {}:{} : {}\n", __FILE__, __LINE__, 0);                              \
        glTexImage2D(a, b, c, d, e, f, g, height, i);                                                                  \
        GLERR(13);                                                                                                     \
    } while (0)
#define glTexSubImage2D2(a, b, c, d, e, f, g, height, i)                                                               \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glTexSubImage2D @ {}:{} : {}\n", __FILE__, __LINE__, 0);                           \
        glTexSubImage2D(a, b, c, d, e, f, g, height, i);                                                               \
        GLERR(14);                                                                                                     \
    } while (0)
#define glGenBuffers2(s, id)                                                                                           \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glGenBuffers @ {}:{} : {}\n", __FILE__, __LINE__, (void*)(id));                    \
        anGenBuffers(s, id);                                                                                           \
        GLERR(15);                                                                                                     \
    } while (0)
#define glBindBuffer2(s, id)                                                                                           \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glBindBuffer @ {}:{} : {}\n", __FILE__, __LINE__, id);                             \
        glBindBuffer(s, id);                                                                                           \
        GLERR(16);                                                                                                     \
    } while (0)
#define glBufferData2(a, b, c, d)                                                                                      \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glBufferData @ {}:{} : {}\n", __FILE__, __LINE__, d);                              \
        glBufferData(a, b, c, d);                                                                                      \
        GLERR(17);                                                                                                     \
    } while (0)
#define glBindTexture2(m, z)                                                                                           \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glBindTexture @ {}:{} : {}\n", __FILE__, __LINE__, z);                             \
        glBindTexture(m, z);                                                                                           \
        GLERR(18);                                                                                                     \
    } while (0)

#define glEnable2(s)                                                                                                   \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glEnable @ {}:{} : {}\n", __FILE__, __LINE__, s);                                  \
        glEnable(s);                                                                                                   \
        GLERR(19);                                                                                                     \
    } while (0)
#define glDisable2(s)                                                                                                  \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glDisable @ {}:{} : {}\n", __FILE__, __LINE__, s);                                 \
        glDisable(s);                                                                                                  \
        GLERR(20);                                                                                                     \
    } while (0)

#define glColor4f2(r, g, b, a)                                                                                         \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glColor4f2 @ {}:{} : ({},{},{},{})\n", __FILE__, __LINE__, r, g, b, a);            \
        glColor4f(r, g, b, a);                                                                                         \
        GLERR(21);                                                                                                     \
    } while (0)

#define glBlendFunc2(src, dst)                                                                                         \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glBlendFunc @ {}:{} : {} - {}\n", __FILE__, __LINE__, src, dst);                   \
        glBlendFunc(src, dst);                                                                                         \
        GLERR(23);                                                                                                     \
    } while (0)
#define glShadeModel2(s)                                                                                               \
    do {                                                                                                               \
        if (Options::debugGl) LOGI("glShadeModel @ {}:{} : {}\n", __FILE__, __LINE__, s);                              \
        glShadeModel(s);                                                                                               \
        GLERR(25);                                                                                                     \
    } while (0)
#else
#define glTranslatef2 glTranslatef
#define glRotatef2 glRotatef
#define glScalef2 glScalef
#define glPushMatrix2 glPushMatrix
#define glPopMatrix2 glPopMatrix
#define glLoadIdentity2 glLoadIdentity

#define glVertexPointer2 glVertexPointer
#define glColorPointer2 glColorPointer
#define glTexCoordPointer2 glTexCoordPointer
#define glEnableClientState2 glEnableClientState
#define glDisableClientState2 glDisableClientState
#define glDrawArrays2 glDrawArrays
#define glDrawElements2 glDrawElements

#define glTexParameteri2 glTexParameteri
#define glTexImage2D2 glTexImage2D
#define glTexSubImage2D2 glTexSubImage2D
#define glGenBuffers2 anGenBuffers
#define glBindBuffer2 glBindBuffer
#define glBufferData2 glBufferData
#define glBindTexture2 glBindTexture

#define glEnable2 glEnable
#define glDisable2 glDisable

#define glColor4f2 glColor4f
#define glBlendFunc2 glBlendFunc
#define glShadeModel2 glShadeModel
#endif

#endif /* NET_MINECRAFT_CLIENT_RENDERER__gles_H__ */
