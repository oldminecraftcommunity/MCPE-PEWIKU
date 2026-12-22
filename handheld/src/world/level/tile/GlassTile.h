#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__GlassTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__GlassTile_H__

//package net.minecraft.world.level.tile;

#include "HalfTransparentTile.h"
#include "../material/Material.h"
#include "../../../util/Random.h"

class GlassTile: public HalfTransparentTile
{
	using super = HalfTransparentTile;
public:
    GlassTile(int id, int tex, const Material* material, bool allowSame)
    :	super(id, tex, material, allowSame)
	{}

    int getResourceCount(Random* random) override {
        return 0;
    }

    int getRenderLayer() override {
        return Tile::RENDERLAYER_ALPHATEST;
    }
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__GlassTile_H__*/
