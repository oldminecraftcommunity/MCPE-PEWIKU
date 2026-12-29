#include <doctest/doctest.h>

#include <cmath>

#include "MobArena.h"
#include "util/Mth.h"
#include "world/entity/animal/Chicken.h"
#include "world/entity/item/ItemEntity.h"
#include "world/entity/monster/Skeleton.h"
#include "world/entity/monster/Spider.h"
#include "world/entity/monster/Zombie.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include "world/level/tile/Tile.h"

namespace {

// A baby zombie on a chicken
struct ChickenJockeyWorld : public MobArena {
    ChickenJockeyWorld() {
        chicken = add(new Chicken(&level), 128.5f, 128.5f);
        chicken->setChickenJockey(true);
        zombie = new Zombie(&level);
        zombie->setBaby(true);
        add(zombie, 128.5f, 128.5f);
        zombie->startRiding(*chicken);
        // Far from the player it would disappear
        zombie->setPersistent();
    }

    Chicken* chicken;
    Zombie* zombie;
};

struct SpiderJockeyWorld : public MobArena {
    SpiderJockeyWorld() {
        spider = add(new Spider(&level), 128.5f, 128.5f);
        skeleton = add(new Skeleton(&level), 128.5f, 128.5f);
        skeleton->startRiding(*spider);
        spider->setPersistent();
        skeleton->setPersistent();
    }

    Spider* spider;
    Skeleton* skeleton;
};

// Moves the player around the middle of the arena, now and then to another side
void circle(Player* player, int tick, float distance) {
    const float angle = tick / 100 * 2.6f;
    player->setPos(128.5f + distance * std::cos(angle), Floor + 1.62f, 128.5f + distance * std::sin(angle));
}

float angleBetween(float a, float b) {
    return std::fabs(Mth::wrapDegrees(a - b));
}

// How a rider turned over some time, in degrees
struct RiderTurns {
    RiderTurns() : fastest(0), farthest(0), farthestLook(0) {}

    void add(const Mob& rider, const Mob& mount) {
        fastest = std::fmax(fastest, std::fabs(rider.yBodyRot - rider.yBodyRotO));
        farthest = std::fmax(farthest, angleBetween(rider.yBodyRot, mount.yBodyRot));
        farthestLook = std::fmax(farthestLook, angleBetween(rider.yHeadRot, mount.yBodyRot));
    }

    // It looks around by itself, but the body neither jumps nor leaves the mount
    void check() const {
        CHECK(fastest > 0);
        CHECK(fastest < 40);
        CHECK(farthest > 10);
        CHECK(farthest < 30.1f);
        CHECK(farthestLook > 45);
        CHECK(farthestLook < 90.1f);
    }

    float fastest, farthest, farthestLook;
};

} // namespace

TEST_CASE("The body of a rider keeps to its mount") {
    RiderTurns zombie, skeleton;
    for (bool isChased : {false, true}) {
        ChickenJockeyWorld chickens;
        SpiderJockeyWorld spiders;
        // Faces the same way as the chicken, a full turn further
        chickens.zombie->moveTo(chickens.zombie->x, chickens.zombie->y, chickens.zombie->z, 360, 0);
        Player* prey = isChased ? chickens.add(new Player(&chickens.level, false), 138.5f, 128.5f)
                                : chickens.addPlayer(134.5f, 128.5f);
        Player* watched = spiders.addPlayer(134.5f, 128.5f);
        for (int i = 0; i < 3000; ++i) {
            if (isChased) {
                circle(prey, i, 10);
                circle(watched, i, 6);
            }
            chickens.tick(1);
            spiders.tick(1);
            REQUIRE(chickens.zombie->isRiding());
            REQUIRE(spiders.skeleton->isRiding());
            zombie.add(*chickens.zombie, *chickens.chicken);
            skeleton.add(*spiders.skeleton, *spiders.spider);
        }
    }
    zombie.check();
    skeleton.check();
}

TEST_CASE("The rider of a chicken picks up what lies on the ground") {
    ChickenJockeyWorld world;
    ItemEntity* sword = new ItemEntity(&world.level, 128.5f, Floor + 0.25f, 128.5f, ItemInstance(Item::sword_iron, 1));
    sword->throwTime = 0;
    world.level.addEntity(sword);
    for (int i = 0; i < 20 && !world.zombie->getCarriedItem(); ++i)
        world.tick(1);
    REQUIRE(world.zombie->getCarriedItem());
    CHECK(world.zombie->getCarriedItem()->id == Item::sword_iron->id);
}

TEST_CASE("A rider hits from its mount") {
    ChickenJockeyWorld world;
    Player* player = world.add(new Player(&world.level, false), 129.2f, 128.5f);
    const int health = player->health;
    for (int i = 0; i < 100 && player->health == health; ++i) {
        player->setPos(world.chicken->x + 0.7f, Floor + 1.62f, world.chicken->z);
        world.tick(1);
    }
    CHECK(player->health < health);
    CHECK(world.zombie->isRiding());
}

TEST_CASE("A mount carries one rider") {
    ChickenJockeyWorld world;
    Zombie* other = world.add(new Zombie(&world.level), 130.5f, 128.5f);
    other->startRiding(*world.chicken);
    CHECK_FALSE(other->isRiding());
    CHECK(world.chicken->getRider() == world.zombie);
}

TEST_CASE("A rider gets off ahead of its mount") {
    ChickenJockeyWorld world;
    world.zombie->yRot = 90; // Along -x
    world.zombie->xRot = 0;
    world.zombie->stopRiding();
    CHECK(world.chicken->x - world.zombie->x == doctest::Approx(0.77f).epsilon(0.02));
    CHECK(world.zombie->z == doctest::Approx(world.chicken->z));
    CHECK(world.zombie->bb.y0 > Floor + 1);
}

TEST_CASE("Under a low ceiling a rider gets off where it sat") {
    ChickenJockeyWorld world;
    world.fill(120, Floor + 2, 120, 140, Floor + 8, 140, Tile::rock->id);
    world.chicken->positionRider(*world.zombie);
    const float x = world.zombie->x, y = world.zombie->y;
    world.zombie->stopRiding();
    CHECK(world.zombie->x == x);
    CHECK(world.zombie->y == y);
    CHECK_FALSE(world.zombie->isInWall());
}

TEST_CASE("A rider leaves its mount once its own head is under water") {
    for (int depth : {1, 5}) {
        SpiderJockeyWorld world;
        world.fill(120, Floor, 120, 140, Floor + depth, 140, Tile::calmWater->id);
        world.tick(3);
        CHECK(world.skeleton->isRiding() == (depth == 1));
    }
}

TEST_CASE("A chicken that lost its rider stays however far the players are") {
    ChickenJockeyWorld world;
    world.addPlayer(20.5f, 20.5f);
    world.zombie->remove();
    world.tick(60);
    CHECK(world.has(world.chicken));
    CHECK_FALSE(world.chicken->getRider());
}
