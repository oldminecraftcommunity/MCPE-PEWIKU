#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__BeetrootTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__BeetrootTile_H__

#include "VegetableTile.h"

// Beetroots, from 0.8: planted from seeds; a ripe one gives up to two seeds and one or two beetroots
class BeetrootTile : public VegetableTile
{
    using super = VegetableTile;

public:
    BeetrootTile(int id, int tex);

    void spawnResources(Level* level, int x, int y, int z, int data, float odds) override;

protected:
    Item* getBaseSeed() override;
};

#endif /* NET_MINECRAFT_WORLD_LEVEL_TILE__BeetrootTile_H__ */
