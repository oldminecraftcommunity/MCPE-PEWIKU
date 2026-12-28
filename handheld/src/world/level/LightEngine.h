#ifndef NET_MINECRAFT_WORLD_LEVEL__LightEngine_H__
#define NET_MINECRAFT_WORLD_LEVEL__LightEngine_H__

#include "LampLight.h"
#include "SkyLight.h"

class Level;
class LevelChunk;
class LightLayer;

// Spreads the light of the sky and of the lamps over the chunks of a level. A cell takes away Tile::lightBlock, and at
// least 1. No light passes a side that the tiles next to it cover, see Tile::getFilledParts.
class LightEngine
{
public:
    explicit LightEngine(Level* level);

    // The chunk has just got its place in the level
    void chunkAdded(LevelChunk* chunk);
    // The cell blocks or emits light in another way than before
    void cellChanged(const LightLayer& layer, int x, int y, int z);
    // Gives the cell its light at once, its neighbours follow in update()
    void setSkyLight(int x, int y, int z, int light);

    void update();

private:
    Level* level;
    SkyLight sky;
    LampLight lamps;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL__LightEngine_H__*/
