#ifndef NET_MINECRAFT_CLIENT_RENDERER__TileCracks_H__
#define NET_MINECRAFT_CLIENT_RENDERER__TileCracks_H__

//package net.minecraft.client.renderer;

#include "../../world/level/TilePos.h"

#include <vector>

// The cracks in tiles that mobs are breaking. Each new stage comes as LevelEvent::TILE_CRACKS;
// cracks that stop growing go away.
class TileCracks
{
public:
    struct Crack {
        TilePos pos;
        int stage;
        int ticksLeft;
    };

    // When several mobs break one tile, the one ahead of the others counts
    void add(const TilePos& pos, int stage);
    void tick();
    void clear();

    const std::vector<Crack>& getAll() const { return cracks; }

private:
    std::vector<Crack> cracks;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__TileCracks_H__*/
