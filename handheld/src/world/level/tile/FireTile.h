#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__FireTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__FireTile_H__

//package net.minecraft.world.level.tile;

#include "Tile.h"

class FireTile : public Tile
{
public:
    static constexpr int FLAME_INSTANT = 60;
    static constexpr int FLAME_EASY = 30;
    static constexpr int FLAME_MEDIUM = 15;
    static constexpr int FLAME_HARD = 5;

    static constexpr int BURN_INSTANT = 100;
    static constexpr int BURN_EASY = 60;
    static constexpr int BURN_MEDIUM = 20;
    static constexpr int BURN_HARD = 5;
    static constexpr int BURN_NEVER = 0;

    FireTile(int id, int tex);

    AABB* getAABB(Level* level, int x, int y, int z) override;
    bool blocksLight();
    bool isSolidRender() override;
    bool isCubeShaped() override;
    int getRenderShape() override;
    int getRenderLayer() override;
    int getResourceCount(Random* random) override;
    int getTickDelay() override;

    void tick(Level* level, int x, int y, int z, Random* random) override;

    bool mayPick() override;
    bool canBurn(LevelSource* level, int x, int y, int z);
    bool mayPlace(Level* level, int x, int y, int z, unsigned char face) override;
    void neighborChanged(Level* level, int x, int y, int z, int type) override;
    void onPlace(Level* level, int x, int y, int z) override;
    void animateTick(Level* level, int x, int y, int z, Random* random) override;

private:
    void setFlammable(Tile* tile, int flame, int burn);
    void checkBurn(Level* level, int x, int y, int z, int chance, Random* random, int age);
    bool isValidFireLocation(Level* level, int x, int y, int z);
    int getFireOdds(Level* level, int x, int y, int z);
    int getFlammability(Level* level, int x, int y, int z, int odds);

    int flameOdds[256];
    int burnOdds[256];
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__FireTile_H__*/
