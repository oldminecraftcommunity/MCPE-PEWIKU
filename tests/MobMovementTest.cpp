#include <doctest/doctest.h>

#include "MobArena.h"
#include "world/entity/animal/Pig.h"
#include "world/level/tile/Tile.h"

TEST_CASE("Snow over ice is not slippery") {
    MobArena arena;
    arena.fill(120, Floor - 1, 120, 140, Floor, 140, Tile::ice->id);
    for (bool isSnowy : { false, true }) {
        if (isSnowy) arena.fill(120, Floor, 120, 140, Floor + 1, 140, Tile::topSnow->id);
        Pig pig(&arena.level);
        pig.moveTo(128.5f, Floor, 128.5f, 0, 0);
        pig.onGround = true;
        pig.xd = 0.1f;
        pig.travel(0, 0);
        CHECK(pig.xd == doctest::Approx(0.1f * 0.91f * (isSnowy ? 0.6f : 0.98f)));
    }
}

TEST_CASE("A web slows a mob in it, not one beside it") {
    MobArena arena;
    arena.level.setTileNoUpdate(130, Floor, 128, Tile::web->id);
    const float halfWidth = 0.45f;
    for (float depth : { 0.0005f, 0.1f }) {
        Pig pig(&arena.level);
        pig.moveTo(130 - halfWidth + depth, Floor, 128.5f, 0, 0);
        pig.move(0, 0, 0); // Finds what it touches
        const float z = pig.z;
        pig.move(0, 0, 0.1f);
        CHECK(pig.z - z == doctest::Approx(depth > 0.01f ? 0.025f : 0.1f).epsilon(0.01));
    }
}

TEST_CASE("A fall of more than three blocks raises dust, the higher the more") {
    MobArena arena;
    const float heights[] = { 2.9f, 5.5f, 8.5f };
    // The last tick of a fall does not count
    const int dust[] = { 0, 50, 80 };
    for (int i = 0; i < 3; ++i) {
        EffectCounter particles(arena.level, "blockdust");
        Pig* pig = arena.add(new Pig(&arena.level), 128.5f, Floor + heights[i], 128.5f);
        arena.tick(40);
        CHECK(pig->onGround);
        CHECK(particles.count == doctest::Approx(dust[i]).epsilon(0.02));
        pig->remove();
        arena.tick(1);
    }
}
