#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__LiquidTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__LiquidTile_H__

//package net.minecraft.world.level.tile;

#include "Tile.h"

/*abstract*/
class LiquidTile: public Tile
{
public:
    static float getHeight(int d);

    int getTexture(int face);
    bool isCubeShaped();
    bool isSolidRender();
    bool mayPick(int data, bool liquid);
    bool shouldRenderFace(LevelSource* level, int x, int y, int z, int face);
    AABB* getAABB(Level* level, int x, int y, int z);
    bool isPathfindable(LevelSource* level, const TilePos& from, int x, int y, int z);
    int getRenderShape();
    int getResource(int data, Random* random);
    int getResourceCount(Random* random);
	int getColor(LevelSource* level, int x, int y, int z);
	void handleEntityInside(Level* level, int x, int y, int z, Entity* e, Vec3& current);
    int getTickDelay();
    CellLight getLight(LevelSource* level, int x, int y, int z);
    virtual void tick(Level* level, int x, int y, int z, Random* random);
    int getRenderLayer();
    void animateTick(Level* level, int x, int y, int z, Random* random);

    static float getSlopeAngle(LevelSource* level, int x, int y, int z, const Material* m);

    virtual void onPlace(Level* level, int x, int y, int z);
    virtual void neighborChanged(Level* level, int x, int y, int z, int type);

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
