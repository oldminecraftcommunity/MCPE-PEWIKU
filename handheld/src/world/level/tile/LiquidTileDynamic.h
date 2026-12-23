#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__LiquidTileDynamic_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__LiquidTileDynamic_H__

//package net.minecraft.world.level.tile;

#include "LiquidTile.h"

class LiquidTileDynamic : public LiquidTile
{
    using super = LiquidTile;

public:
    LiquidTileDynamic(int id, const Material* material);

    void tick(Level* level, int x, int y, int z, Random* random) override;

    /*protected*/
    int getHighest(Level* level, int x, int y, int z, int current);

    void onPlace(Level* level, int x, int y, int z) override;

private:
    void setStatic(Level* level, int x, int y, int z);
    bool canSpreadTo(Level* level, int x, int y, int z);
    bool isWaterBlocking(Level* level, int x, int y, int z);
    bool* getSpread(Level* level, int x, int y, int z);
    void trySpreadTo(Level* level, int x, int y, int z, int neighbor);
    void spread(Level* level, int x, int y, int z, int depth);
    int getSlopeDistance(Level* level, int x, int y, int z, int pass, int from);

    int maxCount;

    static constexpr int NumDirections = 4;

    bool result[NumDirections];
    int dist[NumDirections];
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__LiquidTileDynamic_H__*/
