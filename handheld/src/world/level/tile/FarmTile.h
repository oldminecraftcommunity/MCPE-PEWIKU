#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__FarmTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__FarmTile_H__

//package net.minecraft.world.level.tile;

#include "../../../util/Random.h"
#include "../../Facing.h"
#include "../material/Material.h"
#include "../CellParts.h"
#include "../Level.h"

#include "CropTile.h"
#include "Tile.h"

class FarmTile : public Tile
{
public:
    FarmTile(int id) : Tile(id, Material::dirt) {
        tex = 7 + 5 * 16;
        setTicking(true);
        setShape(0, 0, 0, 1, 15 / 16.0f, 1);
    }

    AABB* getAABB(Level* level, int x, int y, int z) override {
        tmpBB.x0 = (float)x;
        tmpBB.y0 = (float)y;
        tmpBB.z0 = (float)z;
        tmpBB.x1 = (float)(x + 1);
        tmpBB.y1 = (float)(y + 1);
        tmpBB.z1 = (float)(z + 1);
        return &tmpBB;
    }

    bool isSolidRender() override { return false; }

    // The gap above it is less than a half, but light still gets over it
    int getFilledParts(int data) override { return CellParts::LOWER_HALF; }

    bool isCubeShaped() override { return false; }

    int getTexture(int face, int data) override {
        if (face == 1 && data > 0) return tex - 1;
        if (face == 1) return tex;
        return 2;
    }

    void tick(Level* level, int x, int y, int z, Random* random) override {
        if (isNearWater(level, x, y, z)) {
            level->setData(x, y, z, 7);
        } else {
            int moisture = level->getData(x, y, z);
            if (moisture > 0) {
                level->setData(x, y, z, moisture - 1);
            } else {
                if (!isUnderCrops(level, x, y, z)) {
                    level->setTile(x, y, z, Tile::dirt->id);
                }
            }
        }
    }

    void fallOn(Level* level, int x, int y, int z, Entity* entity, float fallDistance) override {
        if (!entity->isPlayer() && !level->getRule(WorldRule::MobGriefing)) return;
        if (!level->isClientSide && level->random.nextFloat() < (fallDistance - .5f)) {
            level->setTile(x, y, z, Tile::dirt->id);
        }
    }

    void neighborChanged(Level* level, int x, int y, int z, int type) override {
        Tile::neighborChanged(level, x, y, z, type);
        const Material* above = level->getMaterial(x, y + 1, z);
        if (above->isSolid()) {
            level->setTile(x, y, z, Tile::dirt->id);
        }
    }

    bool blocksLight() { return true; }

    int getResource(int data, Random* random) override { return Tile::dirt->getResource(0, random); }

private:
    bool isUnderCrops(Level* level, int x, int y, int z) {
        int r = 0;
        for (int xx = x - r; xx <= x + r; xx++)
            for (int zz = z - r; zz <= z + r; zz++) {
                if (CropTile::isCrop(level->getTile(xx, y + 1, zz))) {
                    return true;
                }
            }
        return false;
    }

    bool isNearWater(Level* level, int x, int y, int z) {
        for (int xx = x - 4; xx <= x + 4; xx++) {
            for (int yy = y; yy <= y + 1; yy++) {
                for (int zz = z - 4; zz <= z + 4; zz++) {
                    if (level->getMaterial(xx, yy, zz) == Material::water) {
                        return true;
                    }
                }
            }
        }
        return false;
    }
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__FarmTile_H__*/
