#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__IceTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__IceTile_H__

//package net.minecraft.world.level.tile;

#include "Tile.h"
#include "../material/Material.h"
#include "../LightLayer.h"
#include "../../../util/Random.h"

class IceTile : public Tile
{
    using super = Tile;

public:
    IceTile(int id, int tex) : super(id, tex, Material::ice) {
        friction = 0.98f;
        setTicking(true);
    }

    void playerDestroy(Level* level, Player* player, int x, int y, int z, int data) override {
        const Material* below = level->getMaterial(x, y - 1, z);
        if (below->blocksMotion() || below->isLiquid()) {
            level->setTile(x, y, z, Tile::water->id);
        }
    }

    int getResourceCount(Random* random) override { return 0; }

    int getRenderLayer() override { return RENDERLAYER_BLEND; }

    bool shouldRenderFace(LevelSource* level, int x, int y, int z, int face) override {
        return level->getTile(x, y, z) != id && super::shouldRenderFace(level, x, y, z, face);
    }

    void tick(Level* level, int x, int y, int z, Random* random) override {
        if (level->getBrightness(LightLayer::Block, x, y, z) > 11 - Tile::lightBlock[id]) {
            this->spawnResources(level, x, y, z, level->getData(x, y, z));
            level->setTile(x, y, z, Tile::calmWater->id);
        }
    }
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__IceTile_H__*/
