#include <doctest/doctest.h>

#include "MobArena.h"
#include "world/entity/animal/Pig.h"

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
