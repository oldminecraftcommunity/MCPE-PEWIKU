#include <doctest/doctest.h>

#include "MobArena.h"
#include "world/entity/animal/Chicken.h"
#include "world/entity/animal/Cow.h"
#include "world/entity/animal/Pig.h"
#include "world/entity/animal/Sheep.h"
#include "world/entity/monster/Zombie.h"
#include "world/level/tile/Tile.h"

namespace {

const int BabyAge = -24000;

void checkBox(const Entity& e, float width, float height) {
    CHECK(e.bb.x1 - e.bb.x0 == doctest::Approx(width));
    CHECK(e.bb.y1 - e.bb.y0 == doctest::Approx(height));
    CHECK(e.bb.z1 - e.bb.z0 == doctest::Approx(width));
    CHECK((e.bb.x0 + e.bb.x1) / 2 == doctest::Approx(e.x));
}

template <class T> T* babyAnimal(MobArena& arena) {
    T* baby = new T(&arena.level);
    baby->setAge(BabyAge);
    return baby;
}

} // namespace

TEST_CASE("a baby takes half the room of its parent") {
    MobArena arena(Noon);
    Sheep* sheep = arena.add(new Sheep(&arena.level), 110.5f, 110.5f);
    Sheep* lamb = arena.add(babyAnimal<Sheep>(arena), 120.5f, 120.5f);
    Zombie* zombie = new Zombie(&arena.level);
    zombie->setBaby(true);
    arena.add(zombie, 130.5f, 130.5f);

    checkBox(*lamb, 0.45f, 0.65f);
    arena.tick(5);
    checkBox(*sheep, 0.9f, 1.3f);
    checkBox(*lamb, 0.45f, 0.65f);
    checkBox(*zombie, 0.3f, 0.9f);

    lamb->setAge(0);
    arena.tick(1);
    checkBox(*lamb, 0.9f, 1.3f);
}

TEST_CASE("an animal that grows up beside a wall stays out of it") {
    MobArena arena(Noon);
    arena.fill(121, Floor, 96, 122, Floor + 3, 160, Tile::rock->id);
    Sheep* lamb = arena.add(babyAnimal<Sheep>(arena), 120.7f, 120.5f);
    arena.tick(1);
    lamb->setAge(0);
    CHECK(lamb->bb.x1 <= 121.001f);
    CHECK_FALSE(lamb->isInWall());
}

TEST_CASE("low animals float in deep water") {
    MobArena arena(Noon);
    arena.fill(103, Floor - 8, 103, 153, Floor, 153, Tile::rock->id);
    arena.fill(104, Floor - 8, 104, 152, Floor, 152, Tile::calmWater->id);
    Mob* swimmers[] = {
        arena.add(babyAnimal<Cow>(arena), 110.5f, Floor - 1, 110.5f),
        arena.add(babyAnimal<Sheep>(arena), 118.5f, Floor - 1, 118.5f),
        arena.add(babyAnimal<Pig>(arena), 126.5f, Floor - 1, 126.5f),
        arena.add(babyAnimal<Chicken>(arena), 134.5f, Floor - 1, 134.5f),
        arena.add(new Chicken(&arena.level), 142.5f, Floor - 1, 142.5f),
    };
    for (int second = 0; second < 40; ++second) {
        arena.tick(SharedConstants::TicksPerSecond);
        for (Mob* mob : swimmers) {
            REQUIRE(mob->isAlive());
            REQUIRE(mob->bb.y0 > Floor - 1.5f);
        }
    }
}
