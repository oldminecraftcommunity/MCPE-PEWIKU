#ifndef NET_MINECRAFT_CLIENT_RENDERER__Chunk_H__
#define NET_MINECRAFT_CLIENT_RENDERER__Chunk_H__

//package net.minecraft.client.renderer;

#include <vector>

#include "RebuildQueue.h"
#include "RenderChunk.h"
#include "../../world/level/TilePos.h"
#include "../../world/phys/AABB.h"
#include "../../world/phys/Vec3.h"

class ColdMap;
class Level;
class Entity;
class Culler;
class TileRenderer;
class Tesselator;
class RenderRegion;

// @note: TileEntity stuff is stripped away
class Chunk
{
    // Of the tiles, see Tile::getRenderLayer
    static constexpr int NumTileLayers = 3;

public:
    static constexpr int NumLayers = NumTileLayers + 1;
    // Lies over the opaque layer, see TileRenderer::getCovers
    static constexpr int CoverLayer = NumTileLayers;

    // coldMap, isGroundBlending: see TileRenderer; ptrBuf: a buffer for each layer
    Chunk(Level* level_, ColdMap* coldMap, bool isGroundBlending, int x, int y, int z, int size, GLuint* ptrBuf);

    // False if the chunk is there already
    bool setPos(int x, int y, int z);

    void rebuild();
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
    ChunkChange change = ChunkChange::None;

    RenderChunk renderChunk[NumLayers];

    // How far in blocks a tile changes the look of others: how snow spreads
    static constexpr int Margin = 3;

private:
    // False if there is nothing to draw
    bool buildLayer(int layer, const std::vector<TilePos>& positions, RenderRegion& region, TileRenderer& tileRenderer);
    bool buildCovers(const TileRenderer& tileRenderer);

    ColdMap* coldMap;
    bool isGroundBlending;
    Tesselator& t;
    GLuint* vboBuffers;
    bool compiled = false;
    bool _empty = true;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__Chunk_H__*/
