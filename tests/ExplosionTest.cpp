#include <doctest/doctest.h>

#include "MobArena.h"
#include "TestWorld.h"
#include "world/entity/animal/Pig.h"
#include "world/entity/item/PrimedTnt.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include "world/level/LevelSettings.h"
#include "world/level/tile/Tile.h"

TEST_CASE("tiles that set no resistance have none") {
    initWorldStatics();
    CHECK(Tile::tnt->getExplosionResistance(nullptr) == 0.0f);
    CHECK(Tile::torch->getExplosionResistance(nullptr) == 0.0f);
    CHECK(Tile::grass_carried->getExplosionResistance(nullptr) == 0.0f);
    CHECK(Tile::grass_carried->destroySpeed == 0.0f);
}

TEST_CASE("an explosion primes the TNT next to it") {
    initWorldStatics();
    MemoryLevelStorage storage;
    IRakNetInstance nobody;
    ServerLevel level(&storage, "tnt", LevelSettings(1, GameType::Creative), SharedConstants::GeneratorVersion);
    level.raknetInstance = &nobody;

    const int y = 100;
    for (int x = 100; x < 103; ++x)
        REQUIRE(level.setTile(x, y, 100, Tile::tnt->id));
    level.explode(nullptr, 99.5f, y + 0.5f, 100.5f, 3.1f);

    int primed = 0;
    for (Entity* entity : level.getAllEntities())
        primed += entity->getEntityTypeId() == EntityTypes::IdPrimedTnt;
    CHECK(primed == 3);
    CHECK(level.getTile(100, y, 100) == 0);
}

TEST_CASE("TNT is the deed of the player who lit it, and so is the TNT it lights") {
    MobArena arena;
    Player* player = arena.addPlayer(100.5f, 100.5f);
    REQUIRE(putInHand(player, ItemInstance(Item::flintAndSteel, 1)));
    arena.fill(127, Floor, 128, 129, Floor + 1, 129, Tile::tnt->id);
    CHECK(Tile::tnt->use(&arena.level, 128, Floor, 128, player));
    arena.tick(79);
    Pig* pig = arena.add(new Pig(&arena.level), 133.5f, 128.5f);
    arena.tick(1);
    CHECK(pig->getLastHurtByMob() == player);

    int lit = 0;
    for (Entity* e : arena.level.getAllEntities()) {
        if (e->getEntityTypeId() != EntityTypes::IdPrimedTnt || e->removed) continue;
        ++lit;
        CHECK(((PrimedTnt*)e)->getOwnerId() == player->entityId);
    }
    CHECK(lit == 1);
}
