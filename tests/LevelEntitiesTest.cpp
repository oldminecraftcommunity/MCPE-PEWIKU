#include <doctest/doctest.h>

#include "MobArena.h"
#include "TestWorld.h"
#include "client/multiplayer/MultiPlayerLevel.h"
#include "world/entity/animal/Pig.h"
#include "world/entity/item/ItemEntity.h"
#include "world/item/Item.h"

TEST_CASE("A mob that replaces another is found by its number") {
    MobArena arena;
    Pig* old = arena.add(new Pig(&arena.level), 128.5f, 128.5f);
    Pig* pig = new Pig(&arena.level);
    pig->entityId = old->entityId;
    arena.add(pig, 130.5f, 128.5f);

    arena.tick(1);
    CHECK_FALSE(arena.has(old));
    CHECK(arena.level.getEntity(pig->entityId) == pig);
}

TEST_CASE("The host can give a guest the number of an entity that is gone") {
    initWorldStatics();
    ArenaStorage storage;
    RakNetInstance network;
    MultiPlayerLevel level(&storage, "guest", LevelSettings(1, GameType::Survival), SharedConstants::StorageVersion);
    level.isClientSide = true;
    level.raknetInstance = &network;

    const int number = 5000;
    const auto addItem = [&level] {
        ItemEntity* item = new ItemEntity(&level, 128.5f, 112.5f, 128.5f, ItemInstance(Item::coal));
        item->entityId = number;
        level.addEntity(item);
        return item;
    };
    level.removeEntity(addItem());
    level.tickEntities();
    CHECK(level.getEntity(number) == nullptr);

    const ItemEntity* item = addItem();
    CHECK(level.getEntity(number) == item);
    CHECK(level.getAllEntities().size() == 1);
}
