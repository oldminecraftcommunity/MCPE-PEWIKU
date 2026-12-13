#include <doctest/doctest.h>

#include "world/Facing.h"
#include "world/level/tile/Tile.h"

TEST_CASE("Only some sides of some blocks turn their texture, all four ways as often") {
    int counts[4] = {};
    for (int x = 0; x < 64; ++x)
        for (int y = 0; y < 8; ++y)
            for (int z = 0; z < 64; ++z) {
                const int turn = Tile::dirt->getTextureTurn(Facing::NORTH, x, y, z);
                REQUIRE(turn >= 0);
                REQUIRE(turn < 4);
                ++counts[turn];
                CHECK_FALSE(Tile::grass->getTextureTurn(Facing::NORTH, x, y, z) != 0);
                CHECK_FALSE(Tile::rock->getTextureTurn(Facing::UP, x, y, z) != 0);
            }
    for (int count : counts) {
        CHECK(count > 64 * 64 * 8 / 4 * 0.9f);
        CHECK(count < 64 * 64 * 8 / 4 * 1.1f);
    }
    // Icons are drawn at zero
    CHECK(Tile::dirt->getTextureTurn(Facing::NORTH, 0, 0, 0) == 0);
    // The numbers of 0.11
    CHECK(Tile::grass->getTextureTurn(Facing::UP, 1, 64, 1) == 3);
}
