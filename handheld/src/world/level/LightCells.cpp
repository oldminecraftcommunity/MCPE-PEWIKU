#include "LightCells.h"

#include <algorithm>
#include <cstddef>
#include <cstring>

#include "Level.h"
#include "chunk/LevelChunk.h"
#include "tile/StairTile.h"
#include "tile/Tile.h"

LightCells::LightCells(Level* level) : level(level) {
    forgetChunks();
}

void LightCells::forgetChunks() {
    memset(chunks, 0, sizeof(chunks));
}

LevelChunk* LightCells::getChunk(int xc, int zc) {
    LevelChunk*& chunk = chunks[xc][zc];
    if (!chunk && level->hasChunk(xc, zc)) chunk = level->getChunk(xc, zc);
    return chunk;
}

bool LightCells::isStairs(LevelChunk* chunk, int cell) {
    const int tile = chunk->getBlockData()[getChunkIndex(cell)];
    return Tile::fillsParts[tile] && StairTile::isStairs(tile);
}

void LightCells::addStairsBeside(std::vector<int>& changed) {
    const std::size_t count = changed.size();
    for (std::size_t i = 0; i < count; ++i)
        forEachNeighbour(changed[i], [&](int cell, int face) {
            LevelChunk* chunk = getChunk(cell);
            if (Facing::STEP_Y[face] == 0 && chunk && isStairs(chunk, cell)) changed.push_back(cell);
        });
}

// The shape of stairs depends on their neighbours. As long as one is not loaded, the data alone tells.
int LightCells::getFilledParts(LevelChunk* chunk, int cell) {
    if (isStairs(chunk, cell)) {
        const int x = getX(cell), y = getY(cell), z = getZ(cell);
        if (level->hasChunksAt(x - 1, y, z, x + 1, y, z) && level->hasChunksAt(x, y, z - 1, x, y, z + 1))
            return level->getFilledParts(x, y, z);
    }
    return chunk->getFilledParts(getChunkIndex(cell));
}

int LightCells::getTaken(LevelChunk* chunk, int cell) {
    return (std::max)(1, Tile::lightBlock[chunk->getBlockData()[getChunkIndex(cell)]]);
}

void LightCells::lightChanged(int cell, int was) {
    if (level->hasListeners()) changes.push_back({cell, was});
}

std::vector<LightCells::Change> LightCells::takeChanges() {
    std::vector<Change> taken;
    taken.swap(changes);
    std::stable_sort(taken.begin(), taken.end(), [](const Change& a, const Change& b) { return a.cell < b.cell; });
    const auto end =
        std::unique(taken.begin(), taken.end(), [](const Change& a, const Change& b) { return a.cell == b.cell; });
    taken.erase(end, taken.end());
    return taken;
}

void LightCells::sendChange(int cell) {
    level->sendLightChanged(getX(cell), getY(cell), getZ(cell));
}
