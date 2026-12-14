#include <doctest/doctest.h>

#include "SharedConstants.h"
#include "TestWorld.h"
#include "network/RakNetInstance.h"
#include "server/ServerLevel.h"
#include "world/entity/item/PrimedTnt.h"
#include "world/level/LevelSettings.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/tile/Tile.h"

TEST_CASE("tiles that set no resistance have none") {
    initWorldStatics();
    CHECK(Tile::tnt->getExplosionResistance(NULL) == 0.0f);
    CHECK(Tile::torch->getExplosionResistance(NULL) == 0.0f);
    CHECK(Tile::grass_carried->getExplosionResistance(NULL) == 0.0f);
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
    level.explode(NULL, 99.5f, y + 0.5f, 100.5f, 3.1f);

    int primed = 0;
    for (Entity* entity : level.getAllEntities())
        primed += entity->getEntityTypeId() == EntityTypes::IdPrimedTnt;
    CHECK(primed == 3);
    CHECK(level.getTile(100, y, 100) == 0);
}
