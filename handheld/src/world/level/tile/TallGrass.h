#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__TallGrass_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__TallGrass_H__
#include "Bush.h"
class Pos;
class TallGrass : public Bush
{
public:
    using super = Bush;

public:
    static constexpr int DEAD_SHRUB = 0;
    static constexpr int TALL_GRASS = 1;
    static constexpr int FERN = 3;

    TallGrass(int id, int tex);
    int getTexture(int face, int data) override;
    int getColor();
    int getColor(int auxData) override;
    int getColor(LevelSource* level, int x, int y, int z) override;
    int getResource(int data, Random* random) override;
    void playerDestroy(Level* level, Player* player, int x, int y, int z, int data) override;
};

#endif /* NET_MINECRAFT_WORLD_LEVEL_TILE__TallGrass_H__ */