#include <doctest/doctest.h>

#include <cmath>
#include <set>
#include <vector>

#include "MobArena.h"
#include "TestWorld.h"
#include "world/entity/MobCategory.h"
#include "world/entity/monster/Zombie.h"
#include "world/entity/player/Player.h"
#include "world/level/LevelSettings.h"
#include "world/level/MobPopulation.h"
#include "world/level/MobSpawner.h"
#include "world/level/TilePos.h"
#include "world/level/biome/Biome.h"
#include "world/level/tile/Tile.h"

namespace {

float flatDistance(const Entity& a, const Entity& b) {
    const float dx = a.x - b.x, dz = a.z - b.z;
    return std::sqrt(dx * dx + dz * dz);
}

int countInList(Biome* biome, int mobType) {
    int count = 0;
    for (const Biome::MobSpawnerData& data : biome->getMobs(MobCategory::creature))
        if (data.mobClassId == mobType) ++count;
    return count;
}

} // namespace

TEST_CASE("The spawn caps count the chunks of 0.11 around the player") {
    CHECK(MobPopulation::getCountedChunks() == 48);
    CHECK_FALSE(MobPopulation::isCountedChunk(0, 0));
    CHECK_FALSE(MobPopulation::isCountedChunk(1, 0));
    CHECK(MobPopulation::isCountedChunk(-1, 0));
    CHECK(MobPopulation::isCountedChunk(4, 0));
    CHECK(MobPopulation::isCountedChunk(0, 4));
    CHECK_FALSE(MobPopulation::isCountedChunk(0, -4));
    CHECK_FALSE(MobPopulation::isCountedChunk(-4, 0));
}

TEST_CASE("Spawning goes from the surface down to each cave floor") {
    initWorldStatics();
    MemoryLevelStorage storage;
    ServerLevel level(&storage, "floors", LevelSettings(1, GameType::Creative), SharedConstants::GeneratorVersion);
    // A stone pillar high above the ground with a cave from 119 to 121
    const int x = 128, z = 128;
    for (int y = 115; y <= 125; ++y)
        level.setTile(x, y, z, y >= 119 && y <= 121 ? 0 : Tile::rock->id);

    TilePos pos(x, Level::DEPTH, z);
    REQUIRE(level.findNextTopSolidTileUnder(pos));
    CHECK(pos.y == 125);
    REQUIRE(level.findNextTopSolidTileUnder(pos));
    CHECK(pos.y == 118);
    level.findNextTopSolidTileUnder(pos);
    CHECK(pos.y < 115);
}

TEST_CASE("At midnight monsters spawn away from the player and animals do not") {
    initWorldStatics();
    MemoryLevelStorage storage;
    RakNetInstance network;
    ServerLevel level(&storage, "night", LevelSettings(1, GameType::Survival), SharedConstants::GeneratorVersion);
    level.raknetInstance = &network;
    generateWorld(level);
    Player* player = new Player(&level, false);
    level.addEntity(player);
    player->moveTo(128.5f, (float)level.getTopSolidBlock(128, 128), 128.5f, 0, 0);
    level.setTime(14400);
    level.tick(); // Darkens the sky

    std::set<Entity*> animals;
    for (Entity* e : level.getAllEntities())
        if (e->getCreatureBaseType() == MobTypes::BaseCreature) animals.insert(e);

    for (int i = 0; i < 200; ++i)
        MobSpawner::tick(&level, true, true);

    int monsters = 0;
    for (Entity* e : level.getAllEntities()) {
        if (e->getCreatureBaseType() == MobTypes::BaseCreature && !animals.count(e))
            CHECK(e->getRider()); // Only the chicken of a jockey
        if (e->getCreatureBaseType() != MobTypes::BaseEnemy || e->isRiding()) continue;
        ++monsters;
        CHECK(flatDistance(*e, *player) > 20);
    }
    CHECK(monsters > 0);
}

TEST_CASE("Monsters spawn away from every player") {
    MobArena arena;
    const Player* players[] = {arena.addPlayer(110.5f, 128.5f), arena.addPlayer(145.5f, 128.5f)};
    int monsters = 0;
    for (int round = 0; round < 10; ++round) {
        for (int i = 0; i < 60; ++i)
            MobSpawner::tick(&arena.level, true, true);
        for (Entity* e : arena.level.getAllEntities()) {
            if (e->getCreatureBaseType() != MobTypes::BaseEnemy) continue;
            ++monsters;
            for (const Player* player : players)
                CHECK(flatDistance(*e, *player) > 20);
            e->remove();
        }
        arena.tick(1);
    }
    CHECK(monsters > 20);
}

TEST_CASE("By day monsters of the night leave out of sight of every player") {
    MobArena arena(Noon);
    arena.addPlayer(60.5f, 128.5f);
    Player* neighbour = arena.addPlayer(130.5f, 128.5f);
    // All of them 60 to 85 blocks from the first player
    std::vector<Zombie*> zombies;
    for (int i = 0; i < 20; ++i) {
        zombies.push_back(arena.add(new Zombie(&arena.level), 122.5f + i % 5 * 4, 120.5f + i / 5 * 5));
        zombies.back()->setNightly();
    }
    const auto countLeft = [&] {
        int left = 0;
        for (const Zombie* zombie : zombies)
            if (arena.has(zombie)) ++left;
        return left;
    };

    for (int i = 0; i < 3000; ++i)
        MobSpawner::tick(&arena.level, false, false);
    CHECK(countLeft() == 20);
    arena.removePlayer(neighbour);
    for (int i = 0; i < 3000; ++i)
        MobSpawner::tick(&arena.level, false, false);
    CHECK(countLeft() < 5);
}

TEST_CASE("Forests have more sheep and rainforests more chickens") {
    initWorldStatics();
    CHECK(countInList(Biome::plains, MobTypes::Sheep) == 1);
    CHECK(countInList(Biome::forest, MobTypes::Sheep) == 2);
    CHECK(countInList(Biome::seasonalForest, MobTypes::Sheep) == 2);
    CHECK(countInList(Biome::plains, MobTypes::Chicken) == 1);
    CHECK(countInList(Biome::rainForest, MobTypes::Chicken) == 2);
}
