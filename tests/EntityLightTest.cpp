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

TEST_CASE("What hangs under a roof of slabs is as dark as the room") {
    MobArena arena(Noon);
    const int roof = Floor + 2;
    arena.fill(124, Floor, 124, 131, roof, 131, Tile::rock->id);
    arena.fill(125, Floor, 125, 130, roof, 130, 0);
    arena.fill(124, roof, 124, 131, roof + 1, 131, Tile::stoneSlabHalf->id);
    arena.level.updateLights();
    CHECK(arena.level.getLight(127, roof, 127).sky == 15);

    for (float y = 0.25f; y < 2; y += 0.25f) {
        CAPTURE(y);
        ItemEntity item(&arena.level, 127.5f, Floor + y, 127.5f, ItemInstance(Item::stick, 1));
        CHECK(item.getLight().sky == 0);
    }
}
