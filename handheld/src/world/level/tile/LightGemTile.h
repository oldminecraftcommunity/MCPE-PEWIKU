#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__LightGemTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__LightGemTile_H__
#include "Tile.h"
class LightGemTile : public Tile
{
    using super = Tile;

public:
    LightGemTile(int id, int tex, const Material* material);
    int getResourceCount(Random* random) override;
    int getResource(int data, Random* random) override;
};

#endif /* NET_MINECRAFT_WORLD_LEVEL_TILE__LightGemTile_H__ */