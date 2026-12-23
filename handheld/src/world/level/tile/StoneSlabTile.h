#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__StoneSlabTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__StoneSlabTile_H__

//package net.minecraft.world.level.tile;

#include "Tile.h"

class Level;
class LevelSource;

class StoneSlabTile : public Tile
{
    using super = Tile;

public:
    static constexpr int STONE_SLAB = 0;
    static constexpr int SAND_SLAB = 1;
    static constexpr int WOOD_SLAB = 2;
    static constexpr int COBBLESTONE_SLAB = 3;
    static constexpr int BRICK_SLAB = 4;
    static constexpr int SMOOTHBRICK_SLAB = 5;

    static constexpr int TYPE_MASK = 7;
    static constexpr int TOP_SLOT_BIT = 8;

    static const std::string SLAB_NAMES[];
    static const int SLAB_NAMES_COUNT;

    StoneSlabTile(int id, bool fullSize);

    int getTexture(int face, int data) override;
    int getTexture(int face) override;

    bool isSolidRender() override;
    bool isCubeShaped() override;

    void updateShape(LevelSource* level, int x, int y, int z) override;
    void updateDefaultShape() override;

    void addAABBs(Level* level, int x, int y, int z, const AABB* box, std::vector<AABB>& boxes) override;

    //void onPlace(Level* level, int x, int y, int z);
    int getPlacedOnFaceDataValue(
        Level* level, int x, int y, int z, int face, float clickX, float clickY, float clickZ, int itemValue
    ) override;

    int getResource(int data, Random* random) override;
    int getResourceCount(Random* random) override;

    bool shouldRenderFace(LevelSource* level, int x, int y, int z, int face) override;

    int getFilledParts(int data) override;

protected:
    int getSpawnResourcesAuxValue(int data) override;

private:
    bool fullSize;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__StoneSlabTile_H__*/
