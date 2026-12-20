#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__LiquidTileStatic_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__LiquidTileStatic_H__

//package net.minecraft.world.level.tile;

#include "LiquidTile.h"

class LiquidTileStatic: public LiquidTile
{
	typedef LiquidTile super;
public:
    LiquidTileStatic(int id, const Material* material);

    void neighborChanged(Level* level, int x, int y, int z, int type);
    void tick(Level* level, int x, int y, int z, Random* random);
private:
    bool isFlammable(Level* level, int x, int y, int z);
	void setDynamic(Level* level, int x, int y, int z);
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__LiquidTileStatic_H__*/
