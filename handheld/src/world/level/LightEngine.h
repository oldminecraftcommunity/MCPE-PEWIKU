#ifndef NET_MINECRAFT_WORLD_LEVEL__LightEngine_H__
#define NET_MINECRAFT_WORLD_LEVEL__LightEngine_H__

#include <cstdint>
#include <vector>

#include "LevelConstants.h"

class DataLayer;
class Level;
class LevelChunk;
class LightLayer;

// Spreads the light of the sky and of the blocks over the chunks of a level. After update() every cell has the light
// of its own source or that of its brightest neighbour less what the cell takes away, whichever is more. A cell takes
// away Tile::lightBlock, and at least 1. No light passes a side that the tiles next to it cover, see
// Tile::getFilledParts.
class LightEngine
{
public:
    explicit LightEngine(Level* level);

    // The chunk has just got its place in the level. Of its light only that of the sky from straight above is there,
    // see LevelChunk::recalcHeightmap
    void chunkAdded(LevelChunk* chunk);
    // The cell blocks or emits light in another way than before
    void cellChanged(const LightLayer& layer, int x, int y, int z);
    // Gives the cell its light at once, its neighbours follow in update()
    void set(const LightLayer& layer, int x, int y, int z, int light);

    void update();

private:
    struct Darker {
        int cell;
        int was;
    };
    struct Spread {
        bool isSky;
        std::vector<int> changed;
        std::vector<Darker> darker;
        std::vector<int> brighter[16]; // By their light
        // The cell, the number of the write and the light before it, from the high bits to the low ones
        std::vector<std::uint64_t> writes;
    };

    Spread& getSpread(const LightLayer& layer);
    LevelChunk* getChunk(int xc, int zc);
    LevelChunk* getChunk(int cell);

    static int getSource(const Spread& spread, LevelChunk* chunk, int cell);
    static DataLayer& getLight(const Spread& spread, LevelChunk* chunk);
    static bool isStairs(LevelChunk* chunk, int cell);
    int getFilledParts(LevelChunk* chunk, int cell);

    void addBorder(Spread& spread, LevelChunk* chunk, int xc, int zc);
    void update(Spread& spread);
    void restart(Spread& spread, LevelChunk* chunk, int cell);
    void write(Spread& spread, LevelChunk* chunk, int cell, int light);
    void sendChanges(Spread& spread);

    Level* level;
    Spread sky;
    Spread block;

    // Looked up when needed, only until the end of the call
    LevelChunk* chunks[CHUNK_CACHE_WIDTH][CHUNK_CACHE_WIDTH];

    bool hasListeners;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL__LightEngine_H__*/
