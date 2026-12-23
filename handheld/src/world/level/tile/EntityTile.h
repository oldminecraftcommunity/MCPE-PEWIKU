#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__EntityTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__EntityTile_H__

//package net.minecraft.world.level->tile;

#include "Tile.h"

class Level;
class TileEntity;
class Material;

/*abstract*/
class EntityTile : public Tile
{
    using super = Tile;

public:
    virtual TileEntity* newTileEntity() = 0;

    void onPlace(Level* level, int x, int y, int z) override;
    void onRemove(Level* level, int x, int y, int z) override;

    void triggerEvent(Level* level, int x, int y, int z, int b0, int b1) override;

protected:
    EntityTile(int id, const Material* material);
    EntityTile(int id, int tex, const Material* material);
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__EntityTile_H__*/
