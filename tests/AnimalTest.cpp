#include <doctest/doctest.h>

#include "MobArena.h"
#include "world/entity/animal/Chicken.h"
#include "world/entity/animal/Sheep.h"
#include "world/entity/player/Inventory.h"
#include "world/entity/player/Player.h"
#include "world/entity/projectile/ThrownEgg.h"
#include "world/item/DyePowderItem.h"
#include "world/item/Item.h"
#include "world/level/tile/ClothTile.h"

TEST_CASE("Only chicks hatch from thrown eggs") {
    MobArena arena;
    int chicks = 0;
    for (int i = 0; i < 400; ++i) {
        ThrownEgg* egg = new ThrownEgg(&arena.level, 128.5f, Floor + 0.4f, 128.5f);
        egg->yd = -2;
        arena.level.addEntity(egg);
    }
    arena.tick(3);
    for (Entity* e : arena.level.getAllEntities()) {
        if (e->getEntityTypeId() != MobTypes::Chicken) continue;
        ++chicks;
        Chicken* chicken = (Chicken*)e;
        CHECK(chicken->isBaby());
        CHECK(chicken->health == chicken->getMaxHealth());
    }
    CHECK(chicks > 20);
}

TEST_CASE("Shears break after their last sheep") {
    MobArena arena;
    Player* player = arena.addPlayer(100.5f, 100.5f);
    ItemInstance* shears = putInHand(player, ItemInstance((Item*)Item::shears, 1));
    REQUIRE(shears);
    shears->setAuxValue(shears->getMaxDamage());
    Sheep* sheep = arena.add(new Sheep(&arena.level), 101.5f, 100.5f);
    player->interact(sheep);
    CHECK(sheep->isSheared());
    CHECK_FALSE(player->inventory->getSelected());
}

TEST_CASE("A dye colours a sheep and is used up") {
    MobArena arena;
    Player* player = arena.addPlayer(100.5f, 100.5f);
    ItemInstance* dye = putInHand(player, ItemInstance(Item::dye_powder, 3, DyePowderItem::BLUE));
    REQUIRE(dye);
    Sheep* sheep = arena.add(new Sheep(&arena.level), 101.5f, 100.5f);
    const int blueWool = ClothTile::getTileDataForItemAuxValue(DyePowderItem::BLUE);
    REQUIRE(sheep->getColor() != blueWool);

    player->interact(sheep);
    CHECK(sheep->getColor() == blueWool);
    CHECK(dye->count == 2);
    // It has that colour already
    player->interact(sheep);
    CHECK(dye->count == 2);
}

TEST_CASE("An animal in love gives off a heart every sixteen ticks") {
    MobArena arena;
    Player* player = arena.addPlayer(100.5f, 100.5f);
    REQUIRE(putInHand(player, ItemInstance(Item::wheat, 1)));
    Sheep* sheep = arena.add(new Sheep(&arena.level), 101.5f, 100.5f);
    EffectCounter hearts(arena.level, "heart");

    player->interact(sheep);
    CHECK(hearts.count == 7);
    arena.tick(8);
    CHECK(hearts.count == 8);
    arena.tick(16);
    CHECK(hearts.count == 9);
    arena.tick(600);
    CHECK(hearts.count == 45);
    CHECK_FALSE(sheep->isInLove());
}
