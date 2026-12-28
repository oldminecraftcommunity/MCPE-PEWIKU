#include "LightEngine.h"

#include "Level.h"
#include "LightLayer.h"
#include "chunk/LevelChunk.h"

LightEngine::LightEngine(Level* level) : level(level), sky(level), lamps(level) {}

void LightEngine::cellChanged(const LightLayer& layer, int x, int y, int z) {
    const int cell = LightCells::getCell(x, y, z);
    if (&layer == &LightLayer::Sky)
        sky.cellChanged(cell);
    else
        lamps.cellChanged(cell);
}

void LightEngine::setSkyLight(int x, int y, int z, int light) {
    sky.set(level->getChunk(x >> 4, z >> 4), LightCells::getCell(x, y, z), light);
}

void LightEngine::chunkAdded(LevelChunk* chunk) {
    if (!level->dimension->hasCeiling) sky.chunkAdded(chunk);
    lamps.chunkAdded(chunk);

    // Light can go both ways between the chunk and those beside it. Their stairs get new neighbours.
    for (int face = Facing::NORTH; face <= Facing::EAST; ++face) {
        const int stepX = Facing::STEP_X[face], stepZ = Facing::STEP_Z[face];
        const int xc = chunk->x + stepX, zc = chunk->z + stepZ;
        if (xc < 0 || xc >= CHUNK_CACHE_WIDTH || zc < 0 || zc >= CHUNK_CACHE_WIDTH || !level->hasChunk(xc, zc))
            continue;
        LevelChunk* other = level->getChunk(xc, zc);
        for (int i = 0; i < 16; ++i) {
            const int x = chunk->xt + (stepX == 0 ? i : stepX > 0 ? 15 : 0);
            const int z = chunk->zt + (stepZ == 0 ? i : stepZ > 0 ? 15 : 0);
            for (int y = 0; y < LEVEL_HEIGHT; ++y) {
                const int cell = LightCells::getCell(x, y, z);
                const int otherCell = LightCells::getCell(x + stepX, y, z + stepZ);
                sky.addBorder(chunk, cell, other, otherCell);
                lamps.addBorder(chunk, cell, other, otherCell);
                if (!LightCells::isStairs(other, otherCell)) continue;
                sky.cellChanged(otherCell);
                lamps.cellChanged(otherCell);
            }
        }
    }
}

void LightEngine::update() {
    sky.update();
    lamps.update();
}
