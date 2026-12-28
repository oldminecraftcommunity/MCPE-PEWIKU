#pragma once

#include <cstdint>
#include <vector>

#include "../Facing.h"
#include "LevelConstants.h"

class Level;
class LevelChunk;

// The cells of a level as light goes over them. A cell is x, z and y in one number, as the index in a chunk is
class LightCells
{
public:
    explicit LightCells(Level* level);

    static constexpr int getCell(int x, int y, int z) { return x * StepX + z * StepZ + y; }
    static constexpr int getX(int cell) { return cell >> (YBits + ZBits); }
    static constexpr int getY(int cell) { return cell & (LEVEL_HEIGHT - 1); }
    static constexpr int getZ(int cell) { return cell >> YBits & (LEVEL_DEPTH - 1); }
    static constexpr int getChunkIndex(int cell) {
        return (getX(cell) & 15) << 11 | (getZ(cell) & 15) << 7 | getY(cell);
    }

    // Takes the neighbour and the side of the cell where it is
    template <typename Function> static void forEachNeighbour(int cell, Function function) {
        const int x = getX(cell), y = getY(cell), z = getZ(cell);
        if (x > 0) function(cell - StepX, Facing::WEST);
        if (x < LEVEL_WIDTH - 1) function(cell + StepX, Facing::EAST);
        if (z > 0) function(cell - StepZ, Facing::NORTH);
        if (z < LEVEL_DEPTH - 1) function(cell + StepZ, Facing::SOUTH);
        if (y > 0) function(cell - StepY, Facing::DOWN);
        if (y < LEVEL_HEIGHT - 1) function(cell + StepY, Facing::UP);
    }

    // Chunks that were looked up stay known until this
    void forgetChunks();
    // NULL as long as it is not loaded
    LevelChunk* getChunk(int xc, int zc);
    LevelChunk* getChunk(int cell) { return getChunk(getX(cell) >> 4, getZ(cell) >> 4); }

    static bool isStairs(LevelChunk* chunk, int cell);
    // Adds the stairs beside the cells: they may have another shape now
    void addStairsBeside(std::vector<int>& changed);
    // See Tile::getFilledParts
    int getFilledParts(LevelChunk* chunk, int cell);
    // What the cell takes from the light that comes to it
    static int getTaken(LevelChunk* chunk, int cell);

    // For the listeners of the level: keeps the light that the cell had
    void lightChanged(int cell, int was);
    // They hear of the cells whose light is not what it was. Forgets the changes
    template <typename GetLight> void sendChanges(GetLight getLight) {
        for (const Change& change : takeChanges())
            if (getLight(change.cell) != change.was) sendChange(change.cell);
    }

private:
    static constexpr int YBits = 7;
    static constexpr int ZBits = 8;
    static_assert(LEVEL_HEIGHT == 1 << YBits && LEVEL_DEPTH == 1 << ZBits, "A cell does not fit in its number");

    static constexpr int StepY = 1;
    static constexpr int StepZ = 1 << YBits;
    static constexpr int StepX = 1 << (YBits + ZBits);

    struct Change {
        int cell, was;
    };
    // Each cell once, with its first light
    std::vector<Change> takeChanges();
    void sendChange(int cell);

    Level* level;
    LevelChunk* chunks[CHUNK_CACHE_WIDTH][CHUNK_CACHE_WIDTH];
    std::vector<Change> changes;
};
