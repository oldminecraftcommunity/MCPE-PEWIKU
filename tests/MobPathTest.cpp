#include <doctest/doctest.h>

#include <memory>

#include "MobArena.h"
#include "world/entity/ai/PathNavigation.h"
#include "world/entity/animal/Pig.h"
#include "world/entity/monster/Spider.h"
#include "world/entity/monster/Zombie.h"
#include "world/entity/player/Player.h"
#include "world/level/tile/Tile.h"

TEST_CASE("A path to a mob on the edge of a hole ends on the ground") {
    MobArena arena;
    arena.level.setTileNoUpdate(140, Floor - 1, 140, 0);
    Zombie* zombie = arena.add(new Zombie(&arena.level), 130.5f, 130.5f);
    zombie->onGround = true;
    // Its low corner is over the hole
    Pig* target = arena.add(new Pig(&arena.level), 141.1f, 141.1f);
    const std::unique_ptr<Path> path = zombie->getNavigation()->createPath(target);
    REQUIRE(path);
    CHECK(path->last()->x == 141);
    CHECK(path->last()->y == Floor);
    CHECK(path->last()->z == 141);
}

TEST_CASE("A spider climbs a wall only on its way somewhere") {
    MobArena arena;
    arena.fill(132, Floor, 100, 140, Floor + 4, 156, Tile::rock->id);
    int idleTicks = 0;
    for (int i = 0; i < 4; ++i) {
        Spider* spider = arena.add(new Spider(&arena.level), 131.3f, 104.5f + i * 12);
        arena.tick(1);
        for (int tick = 0; tick < 10; ++tick) {
            spider->xd = 0.3f;
            arena.tick(1);
            CHECK(spider->horizontalCollision);
            const bool hasDestination = spider->getNavigation()->hasDestination();
            CHECK(spider->isClimbing() == hasDestination);
            if (!hasDestination) ++idleTicks;
        }
        spider->remove();
    }
    CHECK(idleTicks > 0);

    arena.add(new Player(&arena.level, false), 133.5f, Floor + 4, 128.5f);
    Spider* spider = arena.add(new Spider(&arena.level), 128.5f, 128.5f);
    int ticks = 0;
    while (ticks < 400 && spider->y < Floor + 3.9f) {
        arena.tick(1);
        ++ticks;
    }
    CHECK(ticks < 400);
}
