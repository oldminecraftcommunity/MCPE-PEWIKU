#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__ChestTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__ChestTile_H__

#include "EntityTile.h"
class Level;
class LevelSource;
class Mob;

#include "../../../util/Random.h"

//package net.minecraft.world.level->tile;

// The data is the side with the lock
class ChestTile : public EntityTile
{
    using super = EntityTile;

public:
    static constexpr int EVENT_SET_OPEN_COUNT = 1;

    ChestTile(int id);

    bool isSolidRender() override;
    bool isCubeShaped() override;
    int getRenderShape() override;

    void setPlacedBy(Level* level, int x, int y, int z, Mob* by) override;
    void onRemove(Level* level, int x, int y, int z) override;

    int getTexture(LevelSource* level, int x, int y, int z, int face) override;
    int getTexture(int face) override;

    bool use(Level* level, int x, int y, int z, Player* player) override;

    TileEntity* newTileEntity() override;

private:
    Random random;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__ChestTile_H__*/
