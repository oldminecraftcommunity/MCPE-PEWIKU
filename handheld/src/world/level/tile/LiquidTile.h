#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__LiquidTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__LiquidTile_H__

//package net.minecraft.world.level.tile;

#include "Tile.h"

/*abstract*/
class LiquidTile : public Tile
{
public:
    static float getHeight(int d);

    int getTexture(int face) override;
    bool isCubeShaped() override;
    bool isSolidRender() override;
    bool mayPick(int data, bool liquid) override;
    bool shouldRenderFace(LevelSource* level, int x, int y, int z, int face) override;
    AABB* getAABB(Level* level, int x, int y, int z) override;
    bool isPathfindable(LevelSource* level, const TilePos& from, int x, int y, int z) override;
    int getRenderShape() override;
    int getResource(int data, Random* random) override;
    int getResourceCount(Random* random) override;
    int getColor(LevelSource* level, int x, int y, int z) override;
    void handleEntityInside(Level* level, int x, int y, int z, Entity* e, Vec3& current) override;
    int getTickDelay() override;
    CellLight getLight(LevelSource* level, int x, int y, int z) override;
    void tick(Level* level, int x, int y, int z, Random* random) override;
    int getRenderLayer() override;
    void animateTick(Level* level, int x, int y, int z, Random* random) override;

    static float getSlopeAngle(LevelSource* level, int x, int y, int z, const Material* m);

    void onPlace(Level* level, int x, int y, int z) override;
    void neighborChanged(Level* level, int x, int y, int z, int type) override;

protected:
    LiquidTile(int id, const Material* material);

    void fizz(Level* level, int x, int y, int z);
    int getDepth(Level* level, int x, int y, int z);
    int getRenderedDepth(LevelSource* level, int x, int y, int z);
    // Lava sets fire to the air next to a flammable tile around it
    void trySpreadFire(Level* level, int x, int y, int z, Random* random);

private:
    // Lava next to water above or beside it turns into obsidian or cobblestone
    bool solidify(Level* level, int x, int y, int z, int xn, int yn, int zn);
    void solidifyNextToWater(Level* level, int x, int y, int z);
    Vec3 getFlow(LevelSource* level, int x, int y, int z);
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__LiquidTile_H__*/
