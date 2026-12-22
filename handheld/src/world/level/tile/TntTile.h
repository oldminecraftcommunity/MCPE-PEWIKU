#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__TntTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__TntTile_H__

//package net.minecraft.world.level.tile;

#include "Tile.h"

class Entity;

class TntTile: public Tile
{
	typedef Tile super;
public:
	static const int EXPLODE_BIT = 1;

	TntTile(int id, int tex);

	int getTexture(int face);
	int getResourceCount(Random* random);

	void neighborChanged(Level* level, int x, int y, int z, int type);
	bool use(Level* level, int x, int y, int z, Player* player);
	void destroy(Level* level, int x, int y, int z, int data);
	void wasExploded(Level* level, int x, int y, int z, Entity* source);

	// Puts lit TNT in place of the tile; the igniter may be NULL
	static void ignite(Level* level, int x, int y, int z, Entity* igniter);
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__TntTile_H__*/
