#include <doctest/doctest.h>

#include <cmath>

#include "MobArena.h"
#include "network/packet/PacketInclude.h"
#include "world/Difficulty.h"
#include "world/entity/animal/Pig.h"
#include "world/entity/monster/Skeleton.h"
#include "world/entity/projectile/Arrow.h"
#include "world/level/tile/FireTile.h"
#include "world/level/tile/Tile.h"

namespace {

// Counts the packets with new motion
struct MotionCounter : public IRakNetInstance {
    void send(Packet& packet) override {
        if (dynamic_cast<SetEntityMotionPacket*>(&packet)) ++count;
    }

    int count = 0;
};

struct ArrowWorld : public MobArena {
    ArrowWorld() {
        level.raknetInstance = &motions;
        pig = add(new Pig(&level), 130.5f, 128.5f);
    }
    ~ArrowWorld() { level.raknetInstance = &network; }

    // Flies along x, three blocks a tick
    Arrow* shoot(float x, float y, float z) {
        Arrow* arrow = new Arrow(&level, x, y, z);
        arrow->xd = 3;
        level.addEntity(arrow);
        return arrow;
    }

    // Two blocks from the pig, and it reaches the pig in one tick
    Arrow* shootAtPig() { return shoot(128.5f, Floor + 0.5f, 128.5f); }

    MotionCounter motions;
    Pig* pig;
};

// What guests hear of a new arrow
struct ArrowListener : public LevelListener {
    void entityAdded(Entity* entity) override {
        if (entity->getEntityTypeId() != EntityTypes::IdArrow) return;
        arrow = entity;
        xd = entity->xd;
        yd = entity->yd;
        zd = entity->zd;
    }

    Entity* arrow = nullptr;
    float xd = 0, yd = 0, zd = 0;
};

} // namespace

TEST_CASE("A skeleton's arrow joins the level with the motion it flies with") {
    ArrowWorld world;
    ArrowListener listener;
    world.level.addListener(&listener);
    Skeleton skeleton(&world.level);
    skeleton.moveTo(122.5f, Floor, 128.5f, 0, 0);
    skeleton.shootAt(world.pig);
    world.level.removeListener(&listener);

    REQUIRE(listener.arrow);
    CHECK(listener.xd == listener.arrow->xd);
    CHECK(listener.yd == listener.arrow->yd);
    CHECK(listener.zd == listener.arrow->zd);
}

TEST_CASE("An arrow hits, and bounces off a mob that was hit a moment ago") {
    ArrowWorld world;
    Arrow* arrow = world.shootAtPig();
    const int health = world.pig->health;
    arrow->tick();
    CHECK(arrow->removed);
    CHECK(world.pig->health < health);

    world.motions.count = 0;
    arrow = world.shootAtPig();
    arrow->onFire = 200;
    arrow->tick();
    CHECK_FALSE(arrow->removed);
    CHECK(arrow->xd < 0);
    CHECK(world.motions.count == 1);
    // Nor does it pass its fire on
    CHECK_FALSE(world.pig->isOnFire());
}

TEST_CASE("At a guest an arrow flies on until the host removes it") {
    ArrowWorld world;
    world.level.isClientSide = true;
    Arrow* arrow = world.shootAtPig();
    arrow->tick();
    CHECK_FALSE(arrow->removed);
    CHECK(arrow->xd > 2);
    CHECK(arrow->x > world.pig->x);
}

TEST_CASE("A burning arrow sets its victim on fire") {
    ArrowWorld world;
    world.level.difficulty = Difficulty::EASY;
    world.shootAtPig()->onFire = 200;
    world.tick(2);
    CHECK(world.pig->onFire > 4 * SharedConstants::TicksPerSecond);
}

TEST_CASE("A burning arrow lights the TNT it sticks in") {
    ArrowWorld world;
    world.level.setTileNoUpdate(131, Floor, 140, Tile::tnt->id);
    Arrow* arrow = world.shoot(128.5f, Floor + 0.5f, 140.5f);
    world.tick(3);
    CHECK(arrow->x > 130.9f);
    CHECK(world.level.getTile(131, Floor, 140) == Tile::tnt->id);

    world.shoot(128.5f, Floor + 0.5f, 140.5f)->onFire = 200;
    world.tick(3);
    CHECK(world.level.getTile(131, Floor, 140) == 0);
    int lit = 0;
    for (Entity* e : world.level.getAllEntities())
        if (e->getEntityTypeId() == EntityTypes::IdPrimedTnt) ++lit;
    CHECK(lit == 1);
}

TEST_CASE("An arrow falls straight down when its tile is gone") {
    ArrowWorld world;
    world.level.setTileNoUpdate(131, Floor + 5, 140, Tile::rock->id);
    Arrow* arrow = world.shoot(128.5f, Floor + 5.5f, 140.5f);
    world.tick(3);
    const float x = arrow->x, y = arrow->y, z = arrow->z;
    REQUIRE(x > 130.9f);

    world.level.setTileNoUpdate(131, Floor + 5, 140, 0);
    world.tick(8);
    CHECK(arrow->x == x);
    CHECK(arrow->y < y - 0.5f);
    CHECK(arrow->z == z);
}

TEST_CASE("An arrow shot from the very face of a tile sticks there") {
    ArrowWorld world;
    world.level.setTileNoUpdate(127, Floor, 140, Tile::rock->id);
    Arrow* arrow = world.shoot(128, Floor + 0.5f, 140.5f);
    arrow->xd = -3;
    world.tick(3);
    REQUIRE(std::isfinite(arrow->x));
    CHECK(arrow->x == doctest::Approx(128));
    CHECK(arrow->y == doctest::Approx(Floor + 0.5f));
}

TEST_CASE("A fast arrow catches fire on its way and hands it over") {
    ArrowWorld world;
    world.fill(129, Floor, 128, 130, Floor + 1, 129, Tile::fire->id);
    world.shootAtPig();
    world.level.tickEntities();
    CHECK(world.pig->health < world.pig->getMaxHealth());
    CHECK(world.pig->isOnFire());

    // Past the pig, with stone to stop in
    world.fill(133, Floor, 130, 134, Floor + 1, 131, Tile::fire->id);
    world.fill(136, Floor, 130, 137, Floor + 2, 131, Tile::rock->id);
    Arrow* arrow = world.shoot(131.5f, Floor + 0.5f, 130.5f);
    world.tick(5);
    CHECK(arrow->isInGround());
    CHECK(arrow->isOnFire());
}

TEST_CASE("An arrow stopped by a mob does not catch the fire behind it") {
    ArrowWorld world;
    world.fill(132, Floor, 128, 133, Floor + 1, 129, Tile::fire->id);
    world.shootAtPig();
    world.level.tickEntities();
    CHECK(world.pig->health < world.pig->getMaxHealth());
    CHECK_FALSE(world.pig->isOnFire());
}
