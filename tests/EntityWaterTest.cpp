#include <doctest/doctest.h>

#include <cmath>

#include "MobArena.h"
#include "world/entity/animal/Pig.h"
#include "world/entity/animal/Sheep.h"
#include "world/entity/projectile/Arrow.h"
#include "world/level/tile/Tile.h"

namespace {

// Water so many blocks deep stands on the floor
struct Pond : public MobArena {
    explicit Pond(int depth, long time = Midnight) : MobArena(time) {
        fill(112, Floor, 112, 144, Floor + depth, 144, Tile::calmWater->id);
    }
};

} // namespace

TEST_CASE("Water one block deep breaks any fall") {
    for (int depth = 0; depth < 2; ++depth) {
        Pond pond(depth);
        int hurt = 0;
        for (int i = 0; i < 12; ++i) {
            Pig* pig = pond.add(new Pig(&pond.level), 128.5f, Floor + 6 + i * 0.27f, 128.5f);
            pond.tick(50);
            if (pig->health < pig->getMaxHealth()) ++hurt;
            pig->remove();
            pond.tick(1);
        }
        CHECK(hurt == (depth == 0 ? 12 : 0));
    }
}

TEST_CASE("Water slows an arrow down") {
    Pond pond(8);
    Arrow* arrow = new Arrow(&pond.level, 114.5f, Floor + 4.5f, 128.5f);
    arrow->xd = 1;
    pond.level.addEntity(arrow);
    pond.tick(1);
    CHECK(arrow->xd == doctest::Approx(0.6f));
}

TEST_CASE("A current pushes once a tick") {
    MobArena arena;
    // Runs along x from its source
    for (int i = 0; i < 4; ++i)
        arena.level.setTileAndDataNoUpdate(128 + i, Floor, 128, Tile::water->id, i);
    Pig pig(&arena.level);
    pig.moveTo(129.5f, Floor, 128.5f, 0, 0);
    pig.baseTick();
    pig.move(0, -0.01f, 0);
    CHECK(pig.isInWater());
    CHECK(pig.xd == doctest::Approx(0.014f));
}

TEST_CASE("The light of a mob in water changes little by little") {
    Pond pond(8, Noon);
    for (int i = 0; i < 40; ++i) {
        pond.level.tick();
        for (int k = 0; k < 50; ++k)
            pond.level.updateLights();
    }
    Sheep* sheep = pond.add(new Sheep(&pond.level), 128.5f, Floor + 0.5f, 128.5f);
    float last = -1, first = -1;
    for (float y = Floor + 0.5f; y < Floor + 9; y += 0.05f) {
        sheep->moveTo(128.5f, y, 128.5f, 0, 0);
        const float sky = sheep->getLight().sky;
        if (last < 0)
            first = sky;
        else
            CHECK(std::fabs(sky - last) <= 0.16f);
        last = sky;
    }
    CHECK(first < 5);
    CHECK(last == 15);
}
