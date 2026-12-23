#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "SharedConstants.h"
#include "TestWorld.h"
#include "server/ServerLevel.h"
#include "util/Random.h"
#include "world/level/LevelConstants.h"
#include "world/level/LevelSettings.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/storage/ExternalFileLevelStorage.h"
#include "world/level/tile/Tile.h"

namespace {

const char* const Folder = "./light-test";

struct Light {
    std::vector<unsigned char> sky, block;
};

std::size_t at(int x, int y, int z) {
    return (static_cast<std::size_t>(x) * LEVEL_DEPTH + z) * LEVEL_HEIGHT + y;
}

Light readLight(Level& level) {
    Light light;
    light.sky.resize(at(LEVEL_WIDTH, 0, 0));
    light.block.resize(light.sky.size());
    for (int x = 0; x < LEVEL_WIDTH; ++x)
        for (int z = 0; z < LEVEL_DEPTH; ++z) {
            LevelChunk* chunk = level.getChunk(x >> 4, z >> 4);
            for (int y = 0; y < LEVEL_HEIGHT; ++y) {
                light.sky[at(x, y, z)] = static_cast<unsigned char>(chunk->skyLight.get(x & 15, y, z & 15));
                light.block[at(x, y, z)] = static_cast<unsigned char>(chunk->blockLight.get(x & 15, y, z & 15));
            }
        }
    return light;
}

int brightestNeighbour(const std::vector<unsigned char>& light, int x, int y, int z) {
    int brightest = 0;
    const auto look = [&](int nextX, int nextY, int nextZ) {
        brightest = (std::max)(brightest, int(light[at(nextX, nextY, nextZ)]));
    };
    if (x > 0) look(x - 1, y, z);
    if (x < LEVEL_WIDTH - 1) look(x + 1, y, z);
    if (z > 0) look(x, y, z - 1);
    if (z < LEVEL_DEPTH - 1) look(x, y, z + 1);
    if (y > 0) look(x, y - 1, z);
    if (y < LEVEL_HEIGHT - 1) look(x, y + 1, z);
    return brightest;
}

// How many cells have another light than their source and their neighbours give
int countWrong(Level& level) {
    const Light light = readLight(level);
    int wrong = 0;
    for (int x = 0; x < LEVEL_WIDTH; ++x)
        for (int z = 0; z < LEVEL_DEPTH; ++z) {
            LevelChunk* chunk = level.getChunk(x >> 4, z >> 4);
            const int height = chunk->getHeightmap(x & 15, z & 15);
            for (int y = 0; y < LEVEL_HEIGHT; ++y) {
                const int tile = chunk->getTile(x & 15, y, z & 15);
                const int taken = (std::max)(1, Tile::lightBlock[tile]);
                const int sky = (std::max)(y >= height ? 15 : 0, brightestNeighbour(light.sky, x, y, z) - taken);
                const int block =
                    (std::max)(int(Tile::lightEmission[tile]), brightestNeighbour(light.block, x, y, z) - taken);
                if (light.sky[at(x, y, z)] != sky || light.block[at(x, y, z)] != block) ++wrong;
            }
        }
    return wrong;
}

void changeTiles(Level& level) {
    const int tiles[] = {
        0, 0, 0, Tile::rock->id, Tile::glass->id, Tile::calmWater->id, Tile::torch->id, Tile::calmLava->id
    };
    Random random(1);
    for (int i = 0; i < 20000; ++i) {
        // Around the corner of four chunks, from under the ground to the top of the world
        const int x = 112 + random.nextInt(32), z = 112 + random.nextInt(32), y = 50 + random.nextInt(78);
        level.setTileNoUpdate(x, y, z, tiles[random.nextInt(8)]);
        if (i % 100 == 0) level.updateLights();
    }
    level.updateLights();
}

} // namespace

TEST_CASE("the light of a world is that of its tiles") {
    const LevelSettings settings(1, GameType::Creative);
    Light saved;
    {
        ExternalFileLevelStorage storage("light-test", Folder);
        ServerLevel level(&storage, "light-test", settings, SharedConstants::GeneratorVersion);
        generateWorld(level);
        CHECK(countWrong(level) == 0);

        changeTiles(level);
        CHECK(countWrong(level) == 0);

        saved = readLight(level);
        for (int x = 0; x < CHUNK_CACHE_WIDTH; ++x)
            for (int z = 0; z < CHUNK_CACHE_WIDTH; ++z)
                storage.save(&level, level.getChunk(x, z));
    }
    {
        ExternalFileLevelStorage storage("light-test", Folder);
        ServerLevel level(&storage, "light-test", settings, SharedConstants::GeneratorVersion);
        readLight(level); // Loads the chunks
        level.updateLights();
        const Light loaded = readLight(level);
        CHECK(loaded.sky == saved.sky);
        CHECK(loaded.block == saved.block);
    }
    std::remove((std::string(Folder) + "/chunks.dat").c_str());
}
