#include <doctest/doctest.h>

#include <vector>

#include "MobArena.h"
#include "world/Difficulty.h"
#include "world/entity/monster/Zombie.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include "world/level/tile/LevelEvent.h"
#include "world/level/tile/Tile.h"

namespace {

struct DoorWorld : public MobArena {
    DoorWorld() { placeDoor(); }

    void placeDoor() {
        level.noNeighborUpdate = true;
        level.setTileAndData(X, Floor, Z, Tile::door_wood->id, 0);
        level.setTileAndData(X, Floor + 1, Z, Tile::door_wood->id, 8);
        level.noNeighborUpdate = false;
    }

    int takeDroppedDoors() { return countOf(takeDrops(), Item::door_wood); }
    bool hasDoor() { return level.getTile(X, Floor, Z) == Tile::door_wood->id; }

    static constexpr int X = 128;
    static constexpr int Z = 128;
};

struct CrackListener : public LevelListener {
    void levelEvent(Player* source, int type, int x, int y, int z, int data) override {
        if (type != LevelEvent::TILE_CRACKS) return;
        CHECK(y == Floor + 1);
        stages.push_back(data);
    }

    std::vector<int> stages;
};

// A zombie and a player on the two sides of the door, in a corridor
struct SiegeWorld : public DoorWorld {
    explicit SiegeWorld(int difficulty) {
        level.difficulty = difficulty;
        fill(X - 6, Floor, Z - 1, X + 7, Floor + 3, Z, Tile::rock->id);
        fill(X - 6, Floor, Z + 1, X + 7, Floor + 3, Z + 2, Tile::rock->id);
        fill(X - 6, Floor, Z, X - 5, Floor + 3, Z + 1, Tile::rock->id);
        fill(X + 6, Floor, Z, X + 7, Floor + 3, Z + 1, Tile::rock->id);
        fill(X, Floor + 2, Z, X + 1, Floor + 3, Z + 1, Tile::rock->id);
        zombie = add(new Zombie(&level), X - 2.5f, Z + 0.5f);
        player = add(new Player(&level, false), X + 4.5f, Z + 0.5f);
    }

    // Until the door is gone, or for so long
    void siege(int seconds) {
        for (int i = 0; i < seconds * SharedConstants::TicksPerSecond && hasDoor(); ++i) {
            zombie->setTarget(player);
            tick(1);
        }
    }

    Zombie* zombie;
    Player* player;
};

} // namespace

TEST_CASE("A player aims at the door whose block its eye is in, not at what is behind") {
    DoorWorld world;
    world.level.setTileNoUpdate(DoorWorld::X - 1, Floor + 1, DoorWorld::Z, Tile::rock->id);

    // Standing against the east face of the closed door, the eye is inside its block, past the thin shape
    const Vec3 eye(DoorWorld::X + 0.4875f, Floor + 1.62f, DoorWorld::Z + 0.5f);
    const HitResult hit = world.level.pickTile(eye, Vec3(eye.x - 5, eye.y, eye.z));

    REQUIRE(hit.isHit());
    CHECK(hit.x == DoorWorld::X);
    CHECK(hit.y == Floor + 1);
    CHECK(hit.z == DoorWorld::Z);
}

TEST_CASE("A mob sees out of the plant that its eyes are in") {
    MobArena arena;
    Zombie* zombie = arena.add(new Zombie(&arena.level), 128.5f, 128.5f);
    Player* player = arena.addPlayer(133.5f, 128.5f);
    arena.level.setTileNoUpdate(128, Floor + 1, 128, Tile::reeds->id);
    CHECK(zombie->canSee(player));
    arena.level.setTileNoUpdate(130, Floor + 1, 128, Tile::rock->id);
    CHECK_FALSE(zombie->canSee(player));
}

TEST_CASE("A door drops once whichever half breaks") {
    DoorWorld world;
    world.level.setTile(DoorWorld::X, Floor, DoorWorld::Z, 0);
    CHECK_FALSE(world.level.getTile(DoorWorld::X, Floor + 1, DoorWorld::Z) == Tile::door_wood->id);
    // Whoever breaks the lower half drops it, as with any other tile
    CHECK(world.takeDroppedDoors() == 0);

    world.placeDoor();
    world.level.setTile(DoorWorld::X, Floor + 1, DoorWorld::Z, 0);
    CHECK_FALSE(world.hasDoor());
    CHECK(world.takeDroppedDoors() == 1);

    world.placeDoor();
    world.level.setTile(DoorWorld::X, Floor - 1, DoorWorld::Z, 0);
    CHECK_FALSE(world.hasDoor());
    CHECK(world.takeDroppedDoors() == 1);
}

TEST_CASE("A zombie cracks a door and on hard breaks it down") {
    SiegeWorld world(Difficulty::HARD);
    CrackListener listener;
    world.level.addListener(&listener);
    world.siege(30);
    world.level.removeListener(&listener);
    CHECK_FALSE(world.hasDoor());
    CHECK(world.takeDroppedDoors() == 1);
    REQUIRE(listener.stages.size() >= 10);
    for (int i = 0; i < 10; ++i)
        CHECK(listener.stages[listener.stages.size() - 10 + i] == i);
}

TEST_CASE("On normal a door holds") {
    SiegeWorld world(Difficulty::NORMAL);
    CrackListener listener;
    world.level.addListener(&listener);
    world.siege(30);
    world.level.removeListener(&listener);
    CHECK(world.hasDoor());
    CHECK(listener.stages.size() > 10);
}
