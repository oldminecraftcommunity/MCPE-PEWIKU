#include <doctest/doctest.h>

#include <cstdio>
#include <string>

#include "MobArena.h"
#include "world/entity/animal/Chicken.h"
#include "world/entity/animal/Pig.h"
#include "world/entity/animal/Sheep.h"
#include "world/entity/monster/Skeleton.h"
#include "world/entity/monster/Zombie.h"
#include "world/entity/player/Player.h"
#include "world/level/storage/ExternalFileLevelStorage.h"
#include "world/level/tile/Tile.h"

namespace {

const char* const Folder = "./mob-save-test";

// Saves the mobs of one level to a file and loads them into the next
void restart(MobArena& from, MobArena& to) {
    ExternalFileLevelStorage file("mob-save-test", Folder);
    file.saveEntities(&from.level, nullptr);
    file.loadEntities(&to.level, nullptr);
    std::remove((std::string(Folder) + "/entities.dat").c_str());
}

// The first mob of the type, or NULL
Mob* findMob(MobArena& arena, int type) {
    for (Entity* e : arena.level.getAllEntities())
        if (e->getEntityTypeId() == type) return (Mob*)e;
    return nullptr;
}

// Behind a wall, so that no zombie sees the player
Player* addPlayer(MobArena& arena, const char* name) {
    arena.fill(134, Floor, 100, 135, Floor + 4, 156, Tile::rock->id);
    Player* player = new Player(&arena.level, false);
    player->name = name;
    return arena.add(player, 140.5f, 128.5f);
}

} // namespace

TEST_CASE("After a restart a monster awaits the player it hunted") {
    MobArena first, second, third;
    first.add(new Zombie(&first.level), 128.5f, 128.5f)->setTarget(addPlayer(first, "Alex"));

    restart(first, second);
    addPlayer(second, "Steve");
    second.tick(10);
    CHECK_FALSE(findMob(second, MobTypes::Zombie)->getTarget());

    restart(second, third);
    addPlayer(third, "Steve");
    Player* alex = addPlayer(third, "Alex");
    third.tick(10);
    CHECK(findMob(third, MobTypes::Zombie)->getTarget() == alex);
}

TEST_CASE("After a restart a monster goes on with the mob it hunted") {
    MobArena first, second;
    first.add(new Pig(&first.level), 140.5f, 110.5f);
    Pig* prey = first.add(new Pig(&first.level), 140.5f, 128.5f);
    first.add(new Pig(&first.level), 140.5f, 146.5f);
    first.add(new Zombie(&first.level), 128.5f, 128.5f)->setTarget(prey);

    restart(first, second);
    second.tick(10);
    Mob* target = findMob(second, MobTypes::Zombie)->getTarget();
    REQUIRE(target);
    const int pig = MobTypes::Pig;
    CHECK(target->getEntityTypeId() == pig);
    CHECK(target->z > 120);
    CHECK(target->z < 137);
}

TEST_CASE("After a restart mobs go on with each other though they see a player") {
    MobArena first, second;
    Skeleton* one = first.add(new Skeleton(&first.level), 128.5f, 128.5f);
    Skeleton* two = first.add(new Skeleton(&first.level), 134.5f, 128.5f);
    one->setTarget(two);
    two->setTarget(one);

    restart(first, second);
    Player* player = second.addPlayer(131.5f, 124.5f);
    player->abilities.invulnerable = false;
    second.tick(3);
    int skeletons = 0;
    for (Entity* e : second.level.getAllEntities()) {
        if (e->getEntityTypeId() != MobTypes::Skeleton) continue;
        ++skeletons;
        Mob* target = ((Mob*)e)->getTarget();
        REQUIRE(target);
        CHECK_FALSE(target->isPlayer());
    }
    CHECK(skeletons == 2);
}

TEST_CASE("After a restart a monster leaves the player for a mob that hurts it") {
    MobArena first, second;
    first.add(new Zombie(&first.level), 128.5f, 128.5f)->setTarget(addPlayer(first, "Alex"));

    restart(first, second);
    Player* alex = addPlayer(second, "Alex");
    second.tick(3);
    Mob* zombie = findMob(second, MobTypes::Zombie);
    REQUIRE(zombie->getTarget() == alex);
    Pig* pig = second.add(new Pig(&second.level), 126.5f, 128.5f);
    zombie->hurt(hitBy(pig), 1);
    second.tick(6);
    CHECK(zombie->getTarget() == pig);
}

TEST_CASE("A new target replaces the one that was saved") {
    MobArena first, second;
    first.add(new Zombie(&first.level), 128.5f, 128.5f)->setTarget(addPlayer(first, "Alex"));

    restart(first, second);
    Mob* zombie = findMob(second, MobTypes::Zombie);
    zombie->setTarget(second.add(new Pig(&second.level), 120.5f, 128.5f));
    zombie->setTarget(nullptr);
    CompoundTag tag;
    zombie->saveWithoutId(&tag);
    CHECK_FALSE(tag.contains("Target"));
    tag.deleteChildren();
}

TEST_CASE("After a restart a rider sits on its mount") {
    MobArena first, second;
    Chicken* chicken = first.add(new Chicken(&first.level), 128.5f, 128.5f);
    Zombie* zombie = new Zombie(&first.level);
    zombie->setBaby(true);
    first.add(zombie, 128.5f, 128.5f)->startRiding(*chicken);

    restart(first, second);
    CHECK(second.level.getAllEntities().size() == 2);
    Mob* rider = findMob(second, MobTypes::Zombie);
    REQUIRE(rider);
    CHECK(rider->isBaby());
    CHECK(rider->getRiding() == findMob(second, MobTypes::Chicken));
}

TEST_CASE("After a restart a mob stands as it stood") {
    MobArena arena;
    Zombie* zombie = arena.add(new Zombie(&arena.level), 128.5f, 128.5f);
    zombie->moveTo(128.5f, Floor, 128.5f, 120, 0);
    CHECK(zombie->yHeadRot == 120);
    CHECK(zombie->yBodyRot == 120);
    zombie->yBodyRot = 70;
    zombie = arena.reload(zombie);
    CHECK(zombie->yHeadRot == 120);
    CHECK(zombie->yBodyRot == 70);

    Sheep* lamb = new Sheep(&arena.level);
    lamb->setAge(-24000);
    arena.add(lamb, 110.5f, 110.5f);
    for (int i = 0; i < 5; ++i) lamb = arena.reload(lamb);
    CHECK(lamb->x == doctest::Approx(110.5f));
    CHECK(lamb->z == doctest::Approx(110.5f));
    CHECK((lamb->bb.x0 + lamb->bb.x1) / 2 == doctest::Approx(110.5f));
}

TEST_CASE("After a restart a zombie has the bonuses it spawned with") {
    MobArena arena;
    const int count = 100;
    int farSighted = 0;
    for (int i = 0; i < count; ++i) {
        Zombie* zombie = arena.add(new Zombie(&arena.level), 128.5f, 128.5f);
        zombie->finalizeMobSpawn();
        zombie->setBaby(i % 2 == 0);
        const float followRange = zombie->getFollowRange(), speed = zombie->getMovementSpeed();
        if (followRange > 40) ++farSighted;

        zombie = arena.reload(arena.reload(zombie));
        CHECK(zombie->getFollowRange() == followRange);
        CHECK(zombie->getMovementSpeed() == speed);
        zombie->setBaby(false);
        CHECK(zombie->getMovementSpeed() == doctest::Approx(0.23f));
        zombie->remove();
    }
    CHECK(farSighted > count * 0.1);
    CHECK(farSighted < count * 0.6);
}

TEST_CASE("After a restart monsters of the night are still such") {
    MobArena arena;
    for (bool isNightly : { false, true }) {
        Zombie* zombie = arena.add(new Zombie(&arena.level), 128.5f, 128.5f);
        if (isNightly) zombie->setNightly();
        CHECK(arena.reload(zombie)->isSurfaceMob() == isNightly);
    }
}
