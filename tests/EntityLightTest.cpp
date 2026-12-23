#include <doctest/doctest.h>

#include "MobArena.h"
#include "world/entity/item/ItemEntity.h"
#include "world/item/Item.h"
#include "world/level/tile/LeafTile.h"
#include "world/level/tile/Tile.h"

TEST_CASE("What lies on a block that light passes is as bright as on stone") {
    MobArena arena(Noon);
    const Tile* const tiles[] = {Tile::rock, Tile::ice, Tile::leaves, Tile::glass, Tile::tnt};
    int x = 120;
    for (const Tile* tile : tiles)
        arena.level.setTile(x += 3, Floor, 128, tile->id);
    for (int i = 0; i < 40; ++i)
        arena.level.updateLights();
    CHECK(arena.level.getLight(126, Floor, 128).sky < 15);

    x = 120;
    for (const Tile* tile : tiles) {
        CAPTURE(tile->id);
        x += 3;
        ItemEntity item(&arena.level, x + 0.5f, Floor + 1.13f, 128.5f, ItemInstance(Item::stick, 1));
        CHECK(item.getLight().sky == 15);
    }
}
