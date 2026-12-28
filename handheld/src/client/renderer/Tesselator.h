#ifndef NET_MINECRAFT_CLIENT_RENDERER__Tesselator_H__
#define NET_MINECRAFT_CLIENT_RENDERER__Tesselator_H__

//package net.minecraft.client.renderer;

#include <map>
#include "RenderChunk.h"
#include "gles.h"
#include "LightColors.h"
#include "VertecDecl.h"
#include "../../world/level/CellLight.h"
#include "../../world/phys/Vec3.h"

using VERTEX = VertexDeclPTC;
using IntGLMap = std::map<GLuint, GLsizei>;

class Tesselator
{
    static constexpr int MAX_MEMORY_USE = 16 * 1024 * 1024;
    static constexpr int MAX_FLOATS = MAX_MEMORY_USE / 4 / 2;

    Tesselator(int size);

public:
    static constexpr int ACCESS_DYNAMIC = 1;
    static constexpr int ACCESS_STATIC = 2;

    static Tesselator instance;

    ~Tesselator();

    void init();
    void clear();

    void begin();
    void begin(int mode);
    void draw();
    RenderChunk end(bool useMine, int bufferId);

    void color(int c);
    void color(int c, int alpha);
    // The light and the alpha go from 0 to 1
    void shadedColor(int c, float light, float alpha);
    void color(float r, float g, float b);
    void color(float r, float g, float b, float a);
    void color(int r, int g, int b);
    void color(int r, int g, int b, int a);
    void color(char r, char g, char b);
    void colorABGR(int c);

    // Vertices with light get its colour from LightTexture when they are drawn
    void light(const CellLight& light, SkyPart part = SkyPart::Whole);

    void normal(float x, float y, float z);
    // While this is on, a vertex holds the normal of its quad in place of a colour. See EntityShading
    void useNormals(bool on);
    void voidBeginAndEndCalls(bool doVoid);

    void tex(float u, float v);
    // Until the end the places in the picture of the blocks turn into those in TerrainTexture
    void useTerrain() { isTerrain = true; }

    void vertex(float x, float y, float z);
    void vertexUV(float x, float y, float z, float u, float v);

    void scale2d(float x, float y);
    void resetScale();

    // Until resetTilt() a cube from 0 to 1 turns into a flat icon: seen from a corner and a bit from above,
    // with its centre at x, y
    void tilt(float x, float y, float size);
    void resetTilt();

    // Neither light
    void noColor();
    void enableColor();

private:
    void setAccessMode(int mode);
    void tiltVertex(float& x, float& y, float& z) const;
    void setQuadNormal(VERTEX* quad) const;

public:
    void offset(float xo, float yo, float zo);
    void offset(const Vec3& v);
    void addOffset(float x, float y, float z);
    void addOffset(const Vec3& v);

    int getVboCount();

    int getColor();

    __inline void beginOverride() {
        begin();
        voidBeginAndEndCalls(true);
    }
    __inline void endOverrideAndDraw() {
        voidBeginAndEndCalls(false);
        draw();
    }
    __inline bool isOverridden() { return _voidBeginEnd; }
    __inline RenderChunk endOverride(int bufferId) {
        voidBeginAndEndCalls(false);
        return end(true, bufferId);
    }

private:
    Tesselator(const Tesselator& rhs) {}
    Tesselator& operator=(const Tesselator& rhs) { return *this; }
    VERTEX* _varray;

    int vertices = 0;

    float xo = 0, yo = 0, zo = 0;
    float u = 0, v = 0;
    unsigned int _color = 0;
    GLshort _light[2];
    float _sx = 1, _sy = 1;
    float _tiltX = 0, _tiltY = 0, _tiltSize = 1;
    bool _tilted = false;

    bool hasColor = false;
    bool hasLight = false;
    bool hasTexture = false;
    bool isTerrain = false;
    bool _noColor = false;
    bool _useNormals = false;
    bool _voidBeginEnd = false;

    bool tesselating = false;

    int vboCounts = 128;
    int vboId = -1;
    GLuint* vboIds;

    int size;
    int totalSize = 0;
    int maxVertices;

    int mode = 0;
    int accessMode = ACCESS_STATIC;

    IntGLMap map;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__Tesselator_H__*/
