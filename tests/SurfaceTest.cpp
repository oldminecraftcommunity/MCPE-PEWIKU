#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>

#include "world/Facing.h"
#include "world/level/GrassColor.h"
#include "world/level/tile/Tile.h"

TEST_CASE("The colour of grass stays near its average") {
    const int Size = 256;
    double sum = 0;
    int darkest = 255, lightest = 0;
    for (int x = 0; x < Size; ++x)
        for (int z = 0; z < Size; ++z) {
            const int difference = (GrassColor::vary(0x808080, x, z) & 0xff) - 0x80;
            CHECK_FALSE(std::abs(difference) > 20);
            sum += difference;
            darkest = (std::min)(darkest, difference);
            lightest = (std::max)(lightest, difference);
        }
    CHECK(std::fabs(sum / (Size * Size)) < 2);
    CHECK(lightest - darkest > 12);
    CHECK(GrassColor::vary(0xff0000, 3, 5) == GrassColor::vary(0xff0000, 3, 5));
}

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
