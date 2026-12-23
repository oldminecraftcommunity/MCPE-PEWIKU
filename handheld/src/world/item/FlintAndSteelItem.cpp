#include "FlintAndSteelItem.h"

#include "../level/Level.h"
#include "../level/tile/Tile.h"
#include "../level/tile/FireTile.h"
#include "../entity/player/Player.h"

FlintAndSteelItem::FlintAndSteelItem(int id) : super(id) {
    setMaxStackSize(1);
    setMaxDamage(64);
}

bool FlintAndSteelItem::useOn(
    ItemInstance* instance, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY,
    float clickZ
) {
    if (face == 0) y--;
    if (face == 1) y++;
    if (face == 2) z--;
    if (face == 3) z++;
    if (face == 4) x--;
    if (face == 5) x++;

    int targetType = level->getTile(x, y, z);
    if (targetType == 0) {
        level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "fire.ignite", 1.0f, level->random.nextFloat() * 0.4f + 0.8f);
        if (!level->isClientSide) level->setTile(x, y, z, Tile::fire->id);
    }

    instance->hurtAndBreak(1, player);
    return true;
}
