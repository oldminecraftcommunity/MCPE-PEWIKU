#ifndef NET_MINECRAFT_CLIENT_RENDERER__EntityShading_H__
#define NET_MINECRAFT_CLIENT_RENDERER__EntityShading_H__

#include "gles.h"

class Vec3;

// Light that a side of an entity gets by its direction, from 1 at the top to 0.45 at the bottom. It scales
// the GL colour of whatever is drawn with normals.
class EntityShading
{
public:
    // The lights stay where the modelview has the world's axes at this moment
    static void begin();
    static void end();
    // For what is drawn without normals
    static float getLight(const Vec3& normal);

    // For a draw call. A normal is three signed bytes.
    static void enableNormals(GLsizei stride, const GLvoid* pointer);
    static void disableNormals();

    // Draws what the Tesselator built with normals
    static void draw(GLuint bufferId, GLsizei vertices);

private:
    static bool isOn;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__EntityShading_H__*/
