#include <doctest/doctest.h>

#include "MobArena.h"
#include "client/renderer/HeldLight.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include "world/level/tile/Tile.h"

namespace {

const Vec3 Camera(128, Floor + 1.62f, 128);

int countLamps() {
    int count = 0;
    for (const HeldLight::Lamp& lamp : HeldLight::getLamps())
        count += lamp.light > 0;
    return count;
}

} // namespace

TEST_CASE("A torch in the hand shines on what is near, and only in the picture") {
    MobArena arena;
    Player* player = arena.addPlayer(128.5f, 128.5f);
    const Vec3 distant(148.5f, Floor + 0.5f, 128.5f), nearby(132.5f, Floor + 0.5f, 128.5f);
    const CellLight dark(0, 3);

    HeldLight::update(arena.level, Camera, 1);
    CHECK_FALSE(HeldLight::isAnywhere());
    CHECK(HeldLight::add(dark, nearby).block == 0);

    putInHand(player, ItemInstance(Tile::torch));
    HeldLight::update(arena.level, Camera, 1);
    REQUIRE(HeldLight::isAnywhere());
    const float light = HeldLight::add(dark, nearby).block;
    CHECK(light > Tile::lightEmission[Tile::torch->id] - 4.2f);
    CHECK(light < Tile::lightEmission[Tile::torch->id] - 3.9f);
    CHECK(HeldLight::add(dark, nearby).sky == 3);
    CHECK(HeldLight::add(dark, distant).block == 0);
    // A brighter place stays as it is
    CHECK(HeldLight::add(CellLight(14, 0), nearby).block == 14);
    CHECK(arena.level.getLight(132, Floor, 128).block == 0);

    putInHand(player, ItemInstance(Item::stick));
    HeldLight::update(arena.level, Camera, 1);
    CHECK_FALSE(HeldLight::isAnywhere());
}

TEST_CASE("Water puts out a torch in the hand, but not a glowing block") {
    MobArena arena;
    Player* player = arena.addPlayer(128.5f, 128.5f);
    arena.fill(126, Floor, 126, 131, Floor + 4, 131, Tile::calmWater->id);

    putInHand(player, ItemInstance(Tile::torch));
    HeldLight::update(arena.level, Camera, 1);
    CHECK_FALSE(HeldLight::isAnywhere());

    putInHand(player, ItemInstance(Tile::lightGem));
    HeldLight::update(arena.level, Camera, 1);
    CHECK(HeldLight::isAnywhere());
}

TEST_CASE("Of many lamps in hands the nearest ones shine") {
    MobArena arena;
    constexpr int Players = HeldLight::MaxLamps + 3;
    // The farthest one is the first in the list of the level
    for (int i = Players; i > 0; --i)
        putInHand(arena.addPlayer(128.5f + i * 2, 128.5f), ItemInstance(Tile::torch));
    HeldLight::update(arena.level, Camera, 1);
    CHECK(countLamps() == HeldLight::MaxLamps);
    for (const HeldLight::Lamp& lamp : HeldLight::getLamps())
        CHECK(lamp.x < 129 + HeldLight::MaxLamps * 2);

    HeldLight::clear();
    CHECK(countLamps() == 0);
}
