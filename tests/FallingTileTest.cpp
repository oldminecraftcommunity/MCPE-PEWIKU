#include <doctest/doctest.h>

#include "MobArena.h"
#include "nbt/Tag.h"
#include "world/entity/item/FallingTile.h"
#include "world/level/tile/Tile.h"

namespace {

// What stands on the floor after a block with this number has been loaded and has landed
int landedFromSave(MobArena& arena, int tile) {
    CompoundTag tag;
    FallingTile(&arena.level, 8.5f, Floor + 3.5f, 8.5f, Tile::sand->id, 0).saveWithoutId(tag);
    tag.putByte("Tile", (char)tile);
    // It is not in its first tick, where it takes the place of the block
    tag.putByte("Time", 5);

    FallingTile* falling = new FallingTile(&arena.level);
    falling->load(tag);
    arena.level.addEntity(falling);
    arena.tick(60);
    CHECK_FALSE(arena.has(falling));
    return arena.level.getTile(8, Floor, 8);
}

} // namespace

TEST_CASE("A falling block of a saved world lands") {
    MobArena arena;
    CHECK(landedFromSave(arena, Tile::sand->id) == Tile::sand->id);
}

TEST_CASE("An unknown falling block of a saved world vanishes") {
    MobArena arena;
    for (int tile : {0, 86, 200}) {
        CAPTURE(tile);
        REQUIRE_FALSE(Tile::tiles[tile]);
        CHECK(landedFromSave(arena, tile) == 0);
    }
}
