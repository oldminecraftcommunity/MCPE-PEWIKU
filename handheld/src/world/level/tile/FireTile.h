#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__FireTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__FireTile_H__

//package net.minecraft.world.level.tile;

#include "Tile.h"

class FireTile: public Tile
{
    int flameOdds[256];
    int burnOdds[256];
public:
    static const int FLAME_INSTANT = 60;
    static const int FLAME_EASY = 30;
    static const int FLAME_MEDIUM = 15;
    static const int FLAME_HARD = 5;

    static const int BURN_INSTANT = 100;
    static const int BURN_EASY = 60;
    static const int BURN_MEDIUM = 20;
    static const int BURN_HARD = 5;
    static const int BURN_NEVER = 0;

    FireTile(int id, int tex);

    AABB* getAABB(Level* level, int x, int y, int z);
    bool blocksLight();
    bool isSolidRender();
    bool isCubeShaped();
    int getRenderShape();
    int getResourceCount(Random* random);
    int getTickDelay();

    void tick(Level* level, int x, int y, int z, Random* random);

    bool mayPick();
    bool canBurn(LevelSource* level, int x, int y, int z);
    int getFlammability(Level* level, int x, int y, int z, int odds);
    bool mayPlace(Level* level, int x, int y, int z, unsigned char face);
    void neighborChanged(Level* level, int x, int y, int z, int type);
    void onPlace(Level* level, int x, int y, int z);
    bool isFlammable(int tile);
    void ignite(Level* level, int x, int y, int z);
    void animateTick(Level* level, int x, int y, int z, Random* random);

private:
    void setFlammable(int id, int flame, int burn);
    void checkBurn(Level* level, int x, int y, int z, int chance, Random* random);
    bool isValidFireLocation(Level* level, int x, int y, int z);
    int getFireOdds(Level* level, int x, int y, int z);
    bool tryIgnite(Level* level, int x, int y, int z);
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__FireTile_H__*/
