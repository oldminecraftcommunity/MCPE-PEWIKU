#ifndef NET_MINECRAFT_CLIENT_RENDERER__Chunk_H__
#define NET_MINECRAFT_CLIENT_RENDERER__Chunk_H__

//package net.minecraft.client.renderer;

#include <vector>

#include "RenderChunk.h"
#include "../../world/level/TilePos.h"
#include "../../world/phys/AABB.h"
#include "../../world/phys/Vec3.h"

class Level;
class Entity;
class Culler;
class Tesselator;
class RenderRegion;

// @note: TileEntity stuff is stripped away
class Chunk
{
    static constexpr int NumLayers = 3;

public:
    Chunk(Level* level_, int x, int y, int z, int size, GLuint* ptrBuf);

    // False if the chunk is there already
    bool setPos(int x, int y, int z);

    void rebuild();
    void setDirty();
    bool isDirty() const;
    bool isBuilt() const;
    void reset();

    float distanceToSqr(const Vec3& point) const;
    float squishedDistanceToSqr(const Entity* player) const;

    RenderChunk& getRenderChunk(int layer);

    bool isEmpty();
    void cull(Culler* culler);

    static void resetUpdates();

    Level* level;

    static int updates; // = 0;

    int x, y, z, xs, ys, zs;
    bool empty[NumLayers];
    int xm, ym, zm;
    float radius;
    AABB bb;

    bool visible = false;

    RenderChunk renderChunk[NumLayers];

private:
    // False if there is nothing to draw
    bool buildLayer(int layer, const std::vector<TilePos>& positions, RenderRegion& region);

    Tesselator& t;
    GLuint* vboBuffers;
    bool compiled = false;
    bool dirty = false;
    bool _empty = true;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__Chunk_H__*/
