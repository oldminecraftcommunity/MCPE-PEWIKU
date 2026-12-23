#include "Chunk.h"

#include <array>

#include "RenderRegion.h"
#include "Tesselator.h"
#include "TileRenderer.h"
#include "culling/Culler.h"
#include "../../world/entity/Entity.h"
#include "../../world/level/tile/Tile.h"
#include "../../world/level/Level.h"
#include "../../util/Mth.h"
#include "../../util/Profiler.h"

/*static*/ int Chunk::updates = 0;

Chunk::Chunk(Level* level_, int x, int y, int z, int size, GLuint* ptrBuf)
    : level(level_), xs(size), ys(size), zs(size), bb(0, 0, 0, 1, 1, 1), t(Tesselator::instance), vboBuffers(ptrBuf) {
    for (int l = 0; l < NumLayers; l++) {
        empty[l] = false;
    }

    radius = Mth::sqrt((float)(xs * xs + ys * ys + zs * zs)) * 0.5f;

    this->x = -999;
    setPos(x, y, z);
}

bool Chunk::setPos(int x, int y, int z) {
    if (x == this->x && y == this->y && z == this->z) return false;

    reset();
    this->x = x;
    this->y = y;
    this->z = z;
    xm = x + xs / 2;
    ym = y + ys / 2;
    zm = z + zs / 2;

    const float xzg = 1.0f;
    const float yp = 2.0f;
    const float yn = 0.0f;
    bb.set(x - xzg, y - yn, z - xzg, x + xs + xzg, y + ys + yp, z + zs + xzg);
    return true;
}

void Chunk::rebuild() {
    PROFILE_ZONE("rebuild chunk");
    updates++;

    // With one block around the chunk
    RenderRegion region(level, x - 1, y - 1, z - 1, xs + 2);

    std::array<std::vector<TilePos>, NumLayers> positions;
    for (int yt = y; yt < y + ys; ++yt)
        for (int zt = z; zt < z + zs; ++zt)
            for (int xt = x; xt < x + xs; ++xt) {
                Tile* tile = Tile::tiles[region.getTile(xt, yt, zt)];
                if (tile && !region.isHidden(xt, yt, zt)) positions[tile->getRenderLayer()].emplace_back(xt, yt, zt);
            }

    _empty = true;
    for (int layer = 0; layer < NumLayers; ++layer) {
        empty[layer] = !buildLayer(layer, positions[layer], region);
        if (!empty[layer]) _empty = false;
    }

    compiled = true;
    dirty = false;
}

bool Chunk::buildLayer(int layer, const std::vector<TilePos>& positions, RenderRegion& region) {
    if (positions.empty()) return false;

    TileRenderer tileRenderer(&region);
    bool isDrawn = false;
    t.begin();
    for (const TilePos& pos : positions) {
        Tile* tile = Tile::tiles[region.getTile(pos.x, pos.y, pos.z)];
        isDrawn |= tileRenderer.tesselateInWorld(tile, pos.x, pos.y, pos.z);
    }
    renderChunk[layer] = t.end(true, vboBuffers[layer]);
    return isDrawn;
}

float Chunk::distanceToSqr(const Vec3& point) const {
    const float xd = point.x - xm;
    const float yd = point.y - ym;
    const float zd = point.z - zm;
    return xd * xd + yd * yd + zd * zd;
}

float Chunk::squishedDistanceToSqr(const Entity* player) const {
    float xd = (float)(player->x - xm);
    float yd = (float)(player->y - ym) * 2;
    float zd = (float)(player->z - zm);
    return xd * xd + yd * yd + zd * zd;
}

void Chunk::reset() {
    for (int i = 0; i < NumLayers; i++) {
        empty[i] = true;
    }
    visible = false;
    compiled = false;
    _empty = true;
}

RenderChunk& Chunk::getRenderChunk(int layer) {
    return renderChunk[layer];
}

void Chunk::cull(Culler* culler) {
    visible = culler->isVisible(bb);
}

bool Chunk::isEmpty() {
    return compiled && _empty; //empty[0] && empty[1] && empty[2];
    //  if (!compiled) return false;
    //  return empty[0] && empty[1];
}

void Chunk::setDirty() {
    dirty = true;
}

bool Chunk::isDirty() const {
    return dirty;
}

bool Chunk::isBuilt() const {
    return compiled;
}

void Chunk::resetUpdates() {
    updates = 0;
}
