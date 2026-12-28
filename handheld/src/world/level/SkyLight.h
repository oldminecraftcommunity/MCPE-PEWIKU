#pragma once

#include <vector>

#include "LightCells.h"

// The light of the sky. After update() every cell has that of the open sky or that of its brightest neighbour less what
// the cell takes away, whichever is more.
class SkyLight
{
public:
    explicit SkyLight(Level* level);

    // Only the light from straight above is there, see LevelChunk::recalcHeightmap
    void chunkAdded(LevelChunk* chunk);
    // Two cells beside each other in a new chunk and in another one
    void addBorder(LevelChunk* chunk, int cell, LevelChunk* other, int otherCell);
    void cellChanged(int cell) { changed.push_back(cell); }
    // Gives the cell its light at once, its neighbours follow in update()
    void set(LevelChunk* chunk, int cell, int light);

    void update();

private:
    struct Darker {
        int cell;
        int was;
    };

    static int getSource(LevelChunk* chunk, int cell);
    static int getLight(LevelChunk* chunk, int cell);
    void write(LevelChunk* chunk, int cell, int light);
    void restart(int cell);
    void takeAway();
    void spread();

    LightCells cells;
    std::vector<int> changed;
    std::vector<Darker> darker;
    std::vector<int> brighter[16]; // By their light
};
