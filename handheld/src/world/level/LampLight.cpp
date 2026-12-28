#include "LampLight.h"

#include <algorithm>
#include <cstddef>

#include "CellParts.h"
#include "chunk/LevelChunk.h"
#include "tile/Tile.h"

LampLight::LampLight(Level* level) : cells(level) {}

LampRay LampLight::getRay(LevelChunk* chunk, int cell) {
    return chunk->lampLight.get(LightCells::getChunkIndex(cell));
}

void LampLight::write(LevelChunk* chunk, int cell, LampRay ray) {
    const int index = LightCells::getChunkIndex(cell);
    cells.lightChanged(cell, chunk->lampLight.get(index).getUnits());
    chunk->lampLight.set(index, ray);
    chunk->blockLight.set(index, ray.getWholeLight());
}

void LampLight::spreadLater(int cell, LampRay ray) {
    const int units = ray.getUnits();
    waiting[units].push_back(cell);
    brightestWaiting = (std::max)(brightestWaiting, units);
}

void LampLight::chunkAdded(LevelChunk* chunk) {
    const unsigned char* tiles = chunk->getBlockData();
    for (int index = 0; index < CHUNK_BLOCK_COUNT; ++index) {
        const int light = Tile::lightEmission[tiles[index]];
        if (light == 0) continue;
        const int cell = LightCells::getCell(chunk->xt + (index >> 11), index & 127, chunk->zt + (index >> 7 & 15));
        const LampRay ray = LampRay::fromLamp(light);
        write(chunk, cell, ray);
        spreadLater(cell, ray);
    }
}

void LampLight::addBorder(LevelChunk* chunk, int cell, LevelChunk* other, int otherCell) {
    const LampRay here = getRay(chunk, cell), there = getRay(other, otherCell);
    if (here == there) return;
    if (!here.isDark()) spreadLater(cell, here);
    if (!there.isDark()) spreadLater(otherCell, there);
}

void LampLight::update() {
    if (changed.empty() && brightestWaiting == 0) return;
    cells.forgetChunks();
    cells.addStairsBeside(changed);
    for (int cell : changed) {
        LevelChunk* chunk = cells.getChunk(cell);
        lost.push_back({cell, getRay(chunk, cell)});
        write(chunk, cell, {});
    }
    changed.clear();
    replaceLost();
    spread();
    cells.sendChanges([this](int cell) { return getRay(cells.getChunk(cell), cell).getUnits(); });
}

LampRay LampLight::findRay(LevelChunk* chunk, int cell) {
    const int taken = LightCells::getTaken(chunk, cell);
    const int parts = cells.getFilledParts(chunk, cell);
    LampRay brightest = LampRay::fromLamp(Tile::lightEmission[chunk->getBlockData()[LightCells::getChunkIndex(cell)]]);
    LightCells::forEachNeighbour(cell, [&](int from, int face) {
        LevelChunk* fromChunk = cells.getChunk(from);
        if (!fromChunk) return;
        const LampRay ray = getRay(fromChunk, from).pass(Facing::OPPOSITE_FACING[face], taken);
        if (!ray.isBrighterThan(brightest)) return;
        if (!CellParts::coverSide(parts, cells.getFilledParts(fromChunk, from), face)) brightest = ray;
    });
    return brightest;
}

// With a lost ray go those that came from it, unless something else gives the same. All these cells take the rays
// that are left around them. Those are darker than what they had, so in spread() their turn is still to come.
void LampLight::replaceLost() {
    for (std::size_t i = 0; i < lost.size(); ++i) {
        const Lost from = lost[i];
        if (from.ray.isDark()) continue;
        LightCells::forEachNeighbour(from.cell, [&](int cell, int face) {
            LevelChunk* chunk = cells.getChunk(cell);
            if (!chunk) return;
            const LampRay ray = getRay(chunk, cell);
            if (ray.isDark() || ray != from.ray.pass(face, LightCells::getTaken(chunk, cell))) return;
            if (findRay(chunk, cell) == ray) return;
            lost.push_back({cell, ray});
            write(chunk, cell, {});
        });
    }
    for (const auto& [cell, was] : lost) {
        LevelChunk* chunk = cells.getChunk(cell);
        const LampRay ray = findRay(chunk, cell);
        if (!ray.isBrighterThan(getRay(chunk, cell))) continue;
        write(chunk, cell, ray);
        spreadLater(cell, ray);
    }
    lost.clear();
}

void LampLight::spread() {
    for (int units = brightestWaiting; units > 0; --units) {
        std::vector<int>& lit = waiting[units];
        for (std::size_t i = 0; i < lit.size(); ++i) {
            const int from = lit[i];
            LevelChunk* fromChunk = cells.getChunk(from);
            const LampRay fromRay = getRay(fromChunk, from);
            if (fromRay.getUnits() != units) continue;
            const int parts = cells.getFilledParts(fromChunk, from);
            LightCells::forEachNeighbour(from, [&](int cell, int face) {
                LevelChunk* chunk = cells.getChunk(cell);
                if (!chunk) return;
                const LampRay ray = fromRay.pass(face, LightCells::getTaken(chunk, cell));
                const LampRay was = getRay(chunk, cell);
                if (!ray.isBrighterThan(was)) return;
                if (CellParts::coverSide(parts, cells.getFilledParts(chunk, cell), face)) return;
                write(chunk, cell, ray);
                spreadLater(cell, ray);
                if (was.isDark()) return;
                lost.push_back({cell, was});
                replaceLost();
            });
        }
        lit.clear();
    }
    brightestWaiting = 0;
}
