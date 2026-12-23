#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__TntTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__TntTile_H__

//package net.minecraft.world.level.tile;

#include "Tile.h"

class Entity;

class TntTile : public Tile
{
    using super = Tile;

public:
    static constexpr int EXPLODE_BIT = 1;

    TntTile(int id, int tex);

    int getTexture(int face) override;
    int getResourceCount(Random* random) override;

    void neighborChanged(Level* level, int x, int y, int z, int type) override;
    bool use(Level* level, int x, int y, int z, Player* player) override;
    void destroy(Level* level, int x, int y, int z, int data) override;
    void wasExploded(Level* level, int x, int y, int z, Entity* source) override;

    // Puts lit TNT in place of the tile; the igniter may be NULL
    static void ignite(Level* level, int x, int y, int z, Entity* igniter);
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__TntTile_H__*/
