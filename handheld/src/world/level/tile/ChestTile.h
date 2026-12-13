#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__ChestTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__ChestTile_H__

#include "EntityTile.h"
class Level;
class LevelSource;
class Mob;

#include "../../../util/Random.h"

//package net.minecraft.world.level->tile;

// The data is the side with the lock
class ChestTile: public EntityTile
{
	typedef EntityTile super;
public:
	static const int EVENT_SET_OPEN_COUNT = 1;

	ChestTile(int id);

	bool isSolidRender();
	bool isCubeShaped();
	int getRenderShape();

	void setPlacedBy(Level* level, int x, int y, int z, Mob* by);
	void onRemove(Level* level, int x, int y, int z);

	int getTexture(LevelSource* level, int x, int y, int z, int face);
	int getTexture(int face);

	bool use(Level* level, int x, int y, int z, Player* player);

	TileEntity* newTileEntity();

private:
	Random random;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__ChestTile_H__*/
