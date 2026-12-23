#include "BeetrootTile.h"

#include "../Level.h"
#include "../../item/Item.h"
#include "../../item/ItemInstance.h"

BeetrootTile::BeetrootTile(int id, int tex) : super(id, tex, &Item::beetroot) {}

// As in 0.8, a beetroot broken in its first two stages gives nothing back
void BeetrootTile::spawnResources(Level* level, int x, int y, int z, int data, float odds) {
    if (level->isClientSide || data <= 1) return;

    if (data < RipeData) {
        spawnItem(level, x, y, z, ItemInstance(getBaseSeed()));
        return;
    }
    const int seeds = level->random.nextInt(3);
    const int beetroots = 1 + level->random.nextInt(2);
    for (int i = 0; i < seeds; ++i)
        spawnItem(level, x, y, z, ItemInstance(getBaseSeed()));
    for (int i = 0; i < beetroots; ++i)
        spawnItem(level, x, y, z, ItemInstance(getBasePlant()));
}

Item* BeetrootTile::getBaseSeed() {
    return Item::seeds_beetroot;
}
