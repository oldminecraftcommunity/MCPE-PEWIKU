#include "LightEngine.h"

#include <algorithm>
#include <cstddef>
#include <cstring>

#include "Level.h"
#include "LightLayer.h"
#include "chunk/LevelChunk.h"
#include "tile/Tile.h"

// A cell is x, z and y in one number, as the index in a chunk is
constexpr int YBits = 7;
constexpr int ZBits = 8;

constexpr int StepY = 1;
constexpr int StepZ = 1 << YBits;
constexpr int StepX = 1 << (YBits + ZBits);

static_assert(LEVEL_HEIGHT == 1 << YBits && LEVEL_DEPTH == 1 << ZBits, "A cell does not fit in its number");

static int getCell(int x, int y, int z) {
    return x * StepX + z * StepZ + y;
}

static int getY(int cell) {
    return cell & (LEVEL_HEIGHT - 1);
}
static int getZ(int cell) {
    return cell >> YBits & (LEVEL_DEPTH - 1);
}
static int getX(int cell) {
    return cell >> (YBits + ZBits);
}

static int getChunkIndex(int cell) {
    return (getX(cell) & 15) << 11 | (getZ(cell) & 15) << 7 | getY(cell);
}

static bool isSky(const LightLayer& layer) {
    return &layer == &LightLayer::Sky;
}

template <typename Function> static void forEachNeighbour(int cell, Function function) {
    const int x = getX(cell), y = getY(cell), z = getZ(cell);
    if (x > 0) function(cell - StepX);
    if (x < LEVEL_WIDTH - 1) function(cell + StepX);
    if (z > 0) function(cell - StepZ);
    if (z < LEVEL_DEPTH - 1) function(cell + StepZ);
    if (y > 0) function(cell - StepY);
    if (y < LEVEL_HEIGHT - 1) function(cell + StepY);
}

LightEngine::LightEngine(Level* level) : level(level), hasListeners(false) {
    sky.isSky = true;
    block.isSky = false;
    memset(chunks, 0, sizeof(chunks));
}

LightEngine::Spread& LightEngine::getSpread(const LightLayer& layer) {
    return isSky(layer) ? sky : block;
}

LevelChunk* LightEngine::getChunk(int xc, int zc) {
    LevelChunk*& chunk = chunks[xc][zc];
    if (!chunk && level->hasChunk(xc, zc)) chunk = level->getChunk(xc, zc);
    return chunk;
}

LevelChunk* LightEngine::getChunk(int cell) {
    return getChunk(getX(cell) >> 4, getZ(cell) >> 4);
}

int LightEngine::getSource(const Spread& spread, LevelChunk* chunk, int cell) {
    const int index = getChunkIndex(cell);
    if (spread.isSky)
        return getY(cell) >= chunk->getHeightmap(index >> 11, index >> 7 & 15) ? Level::MAX_BRIGHTNESS : 0;
    return Tile::lightEmission[chunk->getBlockData()[index]];
}

DataLayer& LightEngine::getLight(const Spread& spread, LevelChunk* chunk) {
    return spread.isSky ? chunk->skyLight : chunk->blockLight;
}

void LightEngine::cellChanged(const LightLayer& layer, int x, int y, int z) {
    getSpread(layer).changed.push_back(getCell(x, y, z));
}

void LightEngine::set(const LightLayer& layer, int x, int y, int z, int light) {
    Spread& spread = getSpread(layer);
    LevelChunk* chunk = level->getChunk(x >> 4, z >> 4);
    const int cell = getCell(x, y, z);
    const Darker darker = {cell, getLight(spread, chunk).get(getChunkIndex(cell))};
    if (darker.was == light) return;

    spread.darker.push_back(darker);
    hasListeners = level->hasListeners();
    write(spread, chunk, cell, light);
}

// Keeps the light before, and lets a lit cell spread its light
void LightEngine::write(Spread& spread, LevelChunk* chunk, int cell, int light) {
    DataLayer& layer = getLight(spread, chunk);
    const int index = getChunkIndex(cell);
    if (hasListeners)
        spread.writes.push_back(
            (std::uint64_t)cell << 36 | (std::uint64_t)spread.writes.size() << 4 | layer.get(index)
        );
    layer.set(index, light);
    if (light > 1) spread.brighter[light].push_back(cell);
}

void LightEngine::chunkAdded(LevelChunk* chunk) {
    memset(chunks, 0, sizeof(chunks));
    chunks[chunk->x][chunk->z] = chunk;

    const unsigned char* tiles = chunk->getBlockData();
    for (int index = 0; index < CHUNK_BLOCK_COUNT; ++index) {
        const int light = Tile::lightEmission[tiles[index]];
        if (light == 0) continue;
        chunk->blockLight.set(index, light);
        block.brighter[light].push_back(getCell(chunk->xt + (index >> 11), index & 127, chunk->zt + (index >> 7 & 15)));
    }

    if (!level->dimension->hasCeiling) {
        for (int x = 0; x < CHUNK_WIDTH; ++x) {
            for (int z = 0; z < CHUNK_DEPTH; ++z) {
                const int height = chunk->getHeightmap(x, z);
                // Of the cells under the open sky only those beside a higher column have something to light
                int top = height + 1;
                if (x > 0) top = (std::max)(top, chunk->getHeightmap(x - 1, z));
                if (x < 15) top = (std::max)(top, chunk->getHeightmap(x + 1, z));
                if (z > 0) top = (std::max)(top, chunk->getHeightmap(x, z - 1));
                if (z < 15) top = (std::max)(top, chunk->getHeightmap(x, z + 1));
                for (int y = (std::min)(top, LEVEL_HEIGHT) - 1; y >= 0; --y) {
                    const int light = chunk->skyLight.get(x, y, z);
                    if (light == 0) break;
                    if (light > 1) sky.brighter[light].push_back(getCell(chunk->xt + x, y, chunk->zt + z));
                }
            }
        }
    }

    for (Spread* spread : {&sky, &block}) {
        if (chunk->x > 0) addBorder(*spread, chunk, chunk->x - 1, chunk->z);
        if (chunk->x < CHUNK_CACHE_WIDTH - 1) addBorder(*spread, chunk, chunk->x + 1, chunk->z);
        if (chunk->z > 0) addBorder(*spread, chunk, chunk->x, chunk->z - 1);
        if (chunk->z < CHUNK_CACHE_WIDTH - 1) addBorder(*spread, chunk, chunk->x, chunk->z + 1);
    }
}

// Light can go both ways through the side that the two chunks share
void LightEngine::addBorder(Spread& spread, LevelChunk* chunk, int xc, int zc) {
    LevelChunk* other = getChunk(xc, zc);
    if (!other) return;

    DataLayer& light = getLight(spread, chunk);
    DataLayer& otherLight = getLight(spread, other);
    const bool isAlongX = xc != chunk->x;
    const int side = xc + zc > chunk->x + chunk->z ? 15 : 0;
    for (int i = 0; i < 16; ++i) {
        const int x = isAlongX ? side : i, z = isAlongX ? i : side;
        const int otherX = isAlongX ? 15 - side : i, otherZ = isAlongX ? i : 15 - side;
        for (int y = 0; y < LEVEL_HEIGHT; ++y) {
            const int here = light.get(x, y, z);
            const int there = otherLight.get(otherX, y, otherZ);
            if (here > there + 1)
                spread.brighter[here].push_back(getCell(chunk->xt + x, y, chunk->zt + z));
            else if (there > here + 1)
                spread.brighter[there].push_back(getCell(other->xt + otherX, y, other->zt + otherZ));
        }
    }
}

void LightEngine::update() {
    memset(chunks, 0, sizeof(chunks));
    hasListeners = level->hasListeners();
    for (Spread* spread : {&sky, &block}) {
        update(*spread);
        sendChanges(*spread);
    }
}

void LightEngine::update(Spread& spread) {
    for (int cell : spread.changed) {
        LevelChunk* chunk = getChunk(cell);
        const Darker darker = {cell, getLight(spread, chunk).get(getChunkIndex(cell))};
        spread.darker.push_back(darker);
        write(spread, chunk, cell, getSource(spread, chunk, cell));
    }
    spread.changed.clear();

    // All the light that may have come through the cells goes away. Where it ends, there is light from elsewhere,
    // and it comes back from there.
    for (std::size_t i = 0; i < spread.darker.size(); ++i) {
        const Darker from = spread.darker[i];
        forEachNeighbour(from.cell, [&](int cell) {
            LevelChunk* chunk = getChunk(cell);
            if (!chunk) return;
            const int light = getLight(spread, chunk).get(getChunkIndex(cell));
            if (light == 0) return;

            const int source = getSource(spread, chunk, cell);
            if (light >= from.was || light == source) {
                if (light > 1) spread.brighter[light].push_back(cell);
                return;
            }
            const Darker darker = {cell, light};
            spread.darker.push_back(darker);
            write(spread, chunk, cell, source);
        });
    }
    spread.darker.clear();

    for (int light = Level::MAX_BRIGHTNESS; light > 1; --light) {
        std::vector<int>& cells = spread.brighter[light];
        for (std::size_t i = 0; i < cells.size(); ++i) {
            const int from = cells[i];
            if (getLight(spread, getChunk(from)).get(getChunkIndex(from)) != light) continue;
            forEachNeighbour(from, [&](int cell) {
                LevelChunk* chunk = getChunk(cell);
                if (!chunk) return;
                const int index = getChunkIndex(cell);
                const int passed = light - (std::max)(1, Tile::lightBlock[chunk->getBlockData()[index]]);
                if (passed > getLight(spread, chunk).get(index)) write(spread, chunk, cell, passed);
            });
        }
        cells.clear();
    }
}

void LightEngine::sendChanges(Spread& spread) {
    std::sort(spread.writes.begin(), spread.writes.end());
    int last = -1;
    for (std::uint64_t written : spread.writes) {
        const int cell = (int)(written >> 36);
        // The first write of a cell has the light that the listeners know
        if (cell == last) continue;
        last = cell;
        const int was = written & 15;
        if (was != getLight(spread, getChunk(cell)).get(getChunkIndex(cell)))
            level->sendLightChanged(getX(cell), getY(cell), getZ(cell));
    }
    spread.writes.clear();
}
