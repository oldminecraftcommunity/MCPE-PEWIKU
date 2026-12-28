#include "SkyLight.h"

#include <algorithm>
#include <cstddef>

#include "CellParts.h"
#include "Level.h"
#include "chunk/LevelChunk.h"

SkyLight::SkyLight(Level* level) : cells(level) {}

int SkyLight::getSource(LevelChunk* chunk, int cell) {
    const int index = LightCells::getChunkIndex(cell);
    return LightCells::getY(cell) >= chunk->getHeightmap(index >> 11, index >> 7 & 15) ? Level::MAX_BRIGHTNESS : 0;
}

int SkyLight::getLight(LevelChunk* chunk, int cell) {
    return chunk->skyLight.get(LightCells::getChunkIndex(cell));
}

// Lets a lit cell spread its light
void SkyLight::write(LevelChunk* chunk, int cell, int light) {
    cells.lightChanged(cell, getLight(chunk, cell));
    chunk->skyLight.set(LightCells::getChunkIndex(cell), light);
    if (light > 1) brighter[light].push_back(cell);
}

void SkyLight::set(LevelChunk* chunk, int cell, int light) {
    const int was = getLight(chunk, cell);
    if (was == light) return;
    darker.push_back({cell, was});
    write(chunk, cell, light);
}

void SkyLight::chunkAdded(LevelChunk* chunk) {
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
                if (light > 1) brighter[light].push_back(LightCells::getCell(chunk->xt + x, y, chunk->zt + z));
            }
        }
    }
}

void SkyLight::addBorder(LevelChunk* chunk, int cell, LevelChunk* other, int otherCell) {
    const int here = getLight(chunk, cell), there = getLight(other, otherCell);
    if (here > there + 1)
        brighter[here].push_back(cell);
    else if (there > here + 1)
        brighter[there].push_back(otherCell);
}

void SkyLight::update() {
    cells.forgetChunks();
    cells.addStairsBeside(changed);
    for (int cell : changed)
        restart(cell);
    changed.clear();
    takeAway();
    spread();
    cells.sendChanges([this](int cell) { return getLight(cells.getChunk(cell), cell); });
}

// Leaves the cell only the light of the open sky, the rest comes from its neighbours again
void SkyLight::restart(int cell) {
    LevelChunk* chunk = cells.getChunk(cell);
    darker.push_back({cell, getLight(chunk, cell)});
    write(chunk, cell, getSource(chunk, cell));
}

// All the light that may have come through the darker cells goes away. Where it ends, there is light from elsewhere,
// and it comes back from there.
void SkyLight::takeAway() {
    for (std::size_t i = 0; i < darker.size(); ++i) {
        const Darker from = darker[i];
        LightCells::forEachNeighbour(from.cell, [&](int cell, int) {
            LevelChunk* chunk = cells.getChunk(cell);
            if (!chunk) return;
            const int light = getLight(chunk, cell);
            if (light == 0) return;

            const int source = getSource(chunk, cell);
            if (light >= from.was || light == source) {
                if (light > 1) brighter[light].push_back(cell);
                return;
            }
            darker.push_back({cell, light});
            write(chunk, cell, source);
        });
    }
    darker.clear();
}

void SkyLight::spread() {
    for (int light = Level::MAX_BRIGHTNESS; light > 1; --light) {
        std::vector<int>& lit = brighter[light];
        for (std::size_t i = 0; i < lit.size(); ++i) {
            const int from = lit[i];
            LevelChunk* fromChunk = cells.getChunk(from);
            if (getLight(fromChunk, from) != light) continue;
            const int parts = cells.getFilledParts(fromChunk, from);
            LightCells::forEachNeighbour(from, [&](int cell, int face) {
                LevelChunk* chunk = cells.getChunk(cell);
                if (!chunk) return;
                const int passed = light - LightCells::getTaken(chunk, cell);
                if (passed <= getLight(chunk, cell)) return;
                if (!CellParts::coverSide(parts, cells.getFilledParts(chunk, cell), face)) write(chunk, cell, passed);
            });
        }
        lit.clear();
    }
}
