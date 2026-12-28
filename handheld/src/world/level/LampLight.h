#pragma once

#include <vector>

#include "LampRay.h"
#include "LightCells.h"

// The light of the tiles that shine: in the open a ball around each. It goes from cell to cell, so a wall stops it.
// Every cell takes the brightest of the rays that its own tile and its neighbours give it. A passed ray is always
// darker than before, so there is only one such light for a world, whatever order its tiles were put in.
class LampLight
{
public:
    explicit LampLight(Level* level);

    // There is no light of lamps in it yet
    void chunkAdded(LevelChunk* chunk);
    // Two cells beside each other in a new chunk and in another one
    void addBorder(LevelChunk* chunk, int cell, LevelChunk* other, int otherCell);
    void cellChanged(int cell) { changed.push_back(cell); }

    void update();

private:
    struct Lost {
        int cell;
        LampRay ray;
    };

    static LampRay getRay(LevelChunk* chunk, int cell);
    void write(LevelChunk* chunk, int cell, LampRay ray);
    void spreadLater(int cell, LampRay ray);
    // The brightest that the tile and the neighbours give
    LampRay findRay(LevelChunk* chunk, int cell);
    void replaceLost();
    void spread();

    static constexpr int MaxUnits = 15 * LampRay::UnitsPerLevel;

    LightCells cells;
    std::vector<int> changed;
    // Cells with the rays that they have no more
    std::vector<Lost> lost;
    // The cells whose neighbours have not got their light yet, by the units of it
    std::vector<int> waiting[MaxUnits + 1];
    int brightestWaiting = 0;
};
