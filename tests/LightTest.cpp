#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "MobArena.h"
#include "SharedConstants.h"
#include "TestWorld.h"
#include "server/ServerLevel.h"
#include "util/Random.h"
#include "world/Facing.h"
#include "world/level/CellParts.h"
#include "world/level/LevelConstants.h"
#include "world/level/LevelSettings.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/storage/ExternalFileLevelStorage.h"
#include "world/level/tile/StairTile.h"
#include "world/level/tile/StoneSlabTile.h"
#include "world/level/tile/Tile.h"
#include "world/phys/AABB.h"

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

bool hasPart(int parts, int x, int y, int z) {
    return (parts >> (x + 2 * y + 4 * z) & 1) != 0;
}

// Whether the tiles on both sides leave no quarter of the side between them open
bool isClosed(Level& level, int x, int y, int z, int face) {
    const int step[3] = {Facing::STEP_X[face], Facing::STEP_Y[face], Facing::STEP_Z[face]};
    const int parts = level.getFilledParts(x, y, z);
    const int nextParts = level.getFilledParts(x + step[0], y + step[1], z + step[2]);
    for (int part = 0; part < 8; ++part) {
        const int at[3] = {part & 1, part >> 1 & 1, part >> 2};
        int next[3];
        bool isAtSide = false;
        for (int axis = 0; axis < 3; ++axis) {
            isAtSide = isAtSide || (step[axis] != 0 && at[axis] == (step[axis] > 0 ? 1 : 0));
            next[axis] = step[axis] == 0 ? at[axis] : 1 - at[axis];
        }
        if (isAtSide && !hasPart(parts, at[0], at[1], at[2]) && !hasPart(nextParts, next[0], next[1], next[2]))
            return false;
    }
    return true;
}

// Of those whose light no closed side stops
int brightestNeighbour(Level& level, const std::vector<unsigned char>& light, int x, int y, int z) {
    int brightest = 0;
    for (int face = 0; face < 6; ++face) {
        const int nextX = x + Facing::STEP_X[face], nextY = y + Facing::STEP_Y[face], nextZ = z + Facing::STEP_Z[face];
        if (nextX < 0 || nextX >= LEVEL_WIDTH || nextZ < 0 || nextZ >= LEVEL_DEPTH) continue;
        if (nextY < 0 || nextY >= LEVEL_HEIGHT) continue;
        if (isClosed(level, x, y, z, face)) continue;
        brightest = (std::max)(brightest, int(light[at(nextX, nextY, nextZ)]));
    }
    return brightest;
}

// Down from above the world to what takes light away or closes a side
int findHeight(Level& level, int x, int z) {
    int y = LEVEL_HEIGHT;
    while (y > 0 && Tile::lightBlock[level.getTile(x, y - 1, z)] == 0 && !isClosed(level, x, y - 1, z, Facing::UP))
        --y;
    return y;
}

// How many cells have another light than their source and their neighbours give
int countWrong(Level& level) {
    const Light light = readLight(level);
    int wrong = 0;
    for (int x = 0; x < LEVEL_WIDTH; ++x)
        for (int z = 0; z < LEVEL_DEPTH; ++z) {
            LevelChunk* chunk = level.getChunk(x >> 4, z >> 4);
            const int height = findHeight(level, x, z);
            if (chunk->getHeightmap(x & 15, z & 15) != height) ++wrong;
            for (int y = 0; y < LEVEL_HEIGHT; ++y) {
                const int tile = chunk->getTile(x & 15, y, z & 15);
                const int taken = (std::max)(1, Tile::lightBlock[tile]);
                const int sky = (std::max)(y >= height ? 15 : 0, brightestNeighbour(level, light.sky, x, y, z) - taken);
                const int block =
                    (std::max)(int(Tile::lightEmission[tile]), brightestNeighbour(level, light.block, x, y, z) - taken);
                if (light.sky[at(x, y, z)] != sky || light.block[at(x, y, z)] != block) ++wrong;
            }
        }
    return wrong;
}

// In a box of that size around the corner of four chunks
void changeTiles(Level& level, int count, int size, int y0, int height) {
    Tile* const tiles[] = {
        Tile::rock,          Tile::glass,       Tile::calmWater,    Tile::torch,    Tile::calmLava,
        Tile::stoneSlabHalf, Tile::stairs_wood, Tile::stairs_stone, Tile::farmland,
    };
    Random random(1);
    for (int i = 0; i < count; ++i) {
        const int x = 128 - size / 2 + random.nextInt(size), z = 128 - size / 2 + random.nextInt(size);
        const int y = y0 + random.nextInt(height);
        const int tile = random.nextInt(3) == 0 ? 0 : tiles[random.nextInt(9)]->id;
        if (random.nextInt(4) == 0)
            level.setDataNoUpdate(x, y, z, random.nextInt(16));
        else
            level.setTileAndDataNoUpdate(x, y, z, tile, random.nextInt(16));
        if (i % 100 == 0) level.updateLights();
    }
    level.updateLights();
}

// The parts of the cell in the boxes of the tile
int getPartsInBoxes(Level& level, int x, int y, int z) {
    const AABB cell((float)x, (float)y, (float)z, x + 1.f, y + 1.f, z + 1.f);
    std::vector<AABB> boxes;
    Tile::tiles[level.getTile(x, y, z)]->addAABBs(&level, x, y, z, &cell, boxes);
    int parts = 0;
    for (int part = 0; part < 8; ++part) {
        const float middleX = x + 0.25f + 0.5f * (part & 1);
        const float middleY = y + 0.25f + 0.5f * (part >> 1 & 1);
        const float middleZ = z + 0.25f + 0.5f * (part >> 2);
        for (const AABB& box : boxes)
            if (box.x0 < middleX && middleX < box.x1 && box.y0 < middleY && middleY < box.y1 && box.z0 < middleZ &&
                middleZ < box.z1)
                parts |= 1 << part;
    }
    return parts;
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

        // From under the ground to the top of the world, then a few cells full of corners
        changeTiles(level, 20000, 32, 50, 78);
        CHECK(countWrong(level) == 0);
        changeTiles(level, 5000, 8, 100, 10);
        CHECK(countWrong(level) == 0);

        saved = readLight(level);
        for (int x = 0; x < CHUNK_CACHE_WIDTH; ++x)
            for (int z = 0; z < CHUNK_CACHE_WIDTH; ++z)
                storage.save(&level, level.getChunk(x, z));
    }
    {
        ExternalFileLevelStorage storage("light-test", Folder);
        ServerLevel level(&storage, "light-test", settings, SharedConstants::GeneratorVersion);
        // One after another, so that a chunk gets its light without those that come after it
        for (int x = 0; x < CHUNK_CACHE_WIDTH; ++x)
            for (int z = 0; z < CHUNK_CACHE_WIDTH; ++z) {
                level.getChunk(x, z);
                level.updateLights();
            }
        const Light loaded = readLight(level);
        CHECK(loaded.sky == saved.sky);
        CHECK(loaded.block == saved.block);
    }
    std::remove((std::string(Folder) + "/chunks.dat").c_str());
}

TEST_CASE("the parts of two cells cover the side between them alone or together") {
    for (int face = 0; face < 6; ++face) {
        CAPTURE(face);
        const int half = CellParts::getHalf(face), nextHalf = CellParts::getHalf(Facing::OPPOSITE_FACING[face]);
        CHECK(CellParts::coverSide(half, 0, face));
        CHECK(CellParts::coverSide(0, nextHalf, face));
        // Those at the far sides of the cells do not touch it
        CHECK_FALSE(CellParts::coverSide(nextHalf, half, face));
        for (int across = 0; across < 6; ++across) {
            if (across / 2 == face / 2) continue;
            const int one = CellParts::getHalf(across), other = CellParts::getHalf(Facing::OPPOSITE_FACING[across]);
            CHECK(CellParts::coverSide(one, other, face));
            CHECK_FALSE(CellParts::coverSide(one, one, face));
        }
    }
}

TEST_CASE("slabs, stairs and farmland fill parts of their cells") {
    const auto half = [](int face) { return CellParts::getHalf(face); };
    const auto stairs = [&](int data) { return Tile::stairs_wood->getFilledParts(data); };

    CHECK(Tile::stoneSlabHalf->getFilledParts(StoneSlabTile::WOOD_SLAB) == half(Facing::DOWN));
    CHECK(
        Tile::stoneSlabHalf->getFilledParts(StoneSlabTile::WOOD_SLAB | StoneSlabTile::TOP_SLOT_BIT) == half(Facing::UP)
    );
    CHECK(Tile::farmland->getFilledParts(7) == half(Facing::DOWN));
    CHECK(stairs(StairTile::DIR_EAST) == (half(Facing::DOWN) | half(Facing::EAST)));
    CHECK(stairs(StairTile::DIR_WEST) == (half(Facing::DOWN) | half(Facing::WEST)));
    CHECK(stairs(StairTile::DIR_SOUTH) == (half(Facing::DOWN) | half(Facing::SOUTH)));
    CHECK(stairs(StairTile::DIR_NORTH | StairTile::UPSIDEDOWN_BIT) == (half(Facing::UP) | half(Facing::NORTH)));
    // These take the light away in the whole cell or not at all
    for (Tile* tile : {Tile::stoneSlab, Tile::rock, Tile::glass, Tile::fence, Tile::trapdoor})
        CHECK_FALSE(Tile::fillsParts[tile->id]);
}

TEST_CASE("stairs in a corner fill the parts of their shape") {
    MobArena arena;
    Level& level = arena.level;
    const int x = 127, y = Floor + 2, z = 127;
    const int None = 8;
    const auto putBeside = [&](int face, int data) {
        const int tile = data == None ? 0 : Tile::stairs_wood->id;
        level.setTileAndDataNoUpdate(x + Facing::STEP_X[face], y, z + Facing::STEP_Z[face], tile, data & 7);
    };
    int wrong = 0, corners = 0;
    for (int data = 0; data < None; ++data) {
        level.setTileAndDataNoUpdate(x, y, z, Tile::stairs_stone->id, data);
        const int front = StairTile::getFront(data);
        const int across = front >= Facing::WEST ? Facing::NORTH : Facing::WEST;
        for (int neighbours = 0; neighbours < 9 * 9 * 4; ++neighbours) {
            putBeside(front, neighbours % 9);
            putBeside(Facing::OPPOSITE_FACING[front], neighbours / 9 % 9);
            // Of these only the same stairs matter
            putBeside(across, (neighbours / 81 & 1) != 0 ? data : None);
            putBeside(Facing::OPPOSITE_FACING[across], (neighbours / 81 & 2) != 0 ? data : None);

            const int parts = level.getFilledParts(x, y, z);
            if (parts != getPartsInBoxes(level, x, y, z)) ++wrong;
            if (parts != Tile::stairs_stone->getFilledParts(data)) ++corners;
        }
    }
    CHECK(wrong == 0);
    CHECK(corners > 500);
}

TEST_CASE("light goes over the step of stairs, but not through a corner") {
    MobArena arena(Noon);
    Level& level = arena.level;
    // The way to a cell in the rock goes past stairs, across their front
    arena.fill(125, Floor, 125, 130, Floor + 2, 130, Tile::rock->id);
    arena.fill(127, Floor, 125, 128, Floor + 1, 129, 0);
    level.setTileAndDataNoUpdate(127, Floor, 127, Tile::stairs_wood->id, StairTile::DIR_EAST);
    level.updateLights();
    const auto skyLight = [&](int z) { return level.getLight(127, Floor, z).sky; };
    CHECK(skyLight(126) == 13);
    CHECK(skyLight(127) == 12);
    CHECK(skyLight(128) == 11);

    const auto putInFront = [&](int tile, int data) {
        level.setTileAndDataNoUpdate(126, Floor, 127, tile, data);
        level.updateLights();
    };
    putInFront(Tile::stairs_wood->id, StairTile::DIR_SOUTH);
    CHECK(skyLight(127) == 12);
    CHECK(skyLight(128) == 0);
    putInFront(Tile::stairs_wood->id, StairTile::DIR_NORTH);
    CHECK(skyLight(126) == 13);
    CHECK(skyLight(127) == 0);
    CHECK(skyLight(128) == 0);
    putInFront(Tile::rock->id, 0);
    CHECK(skyLight(127) == 12);
    CHECK(skyLight(128) == 11);
}

TEST_CASE("no light passes between stairs that close a wall together") {
    MobArena arena(Noon);
    Level& level = arena.level;
    // A room in the rock with stairs instead of the wall to the south, three high and three wide
    arena.fill(124, Floor, 124, 131, Floor + 5, 129, Tile::rock->id);
    arena.fill(125, Floor + 1, 125, 130, Floor + 4, 128, 0);
    const auto putStairs = [&](int x, int y, int data) {
        level.setTileAndDataNoUpdate(x, y, 128, Tile::stairs_wood->id, data);
    };
    const auto skyLight = [&] {
        level.updateLights();
        return level.getLight(127, Floor + 2, 127).sky;
    };
    const auto putWall = [&](int data) {
        for (int x = 126; x < 129; ++x)
            for (int y = Floor + 1; y < Floor + 4; ++y)
                putStairs(x, y, data);
    };
    // With the steps to the room or to the outside
    putWall(StairTile::DIR_SOUTH);
    CHECK(skyLight() == 0);
    putWall(StairTile::DIR_NORTH);
    CHECK(skyLight() == 0);

    // One with its step to the room among those that have it outside: each covers another half of their side
    putStairs(127, Floor + 2, StairTile::DIR_SOUTH);
    CHECK(skyLight() == 0);
    CHECK(level.getLight(127, Floor + 2, 128).sky == 0);
    CHECK(level.getLight(126, Floor + 2, 128).sky == 14);
    putStairs(127, Floor + 2, StairTile::DIR_SOUTH | StairTile::UPSIDEDOWN_BIT);
    CHECK(skyLight() == 0);

    level.setTileNoUpdate(127, Floor + 2, 128, 0);
    CHECK(skyLight() == 13);
}

TEST_CASE("a room is dark under slabs and stairs") {
    MobArena arena(Noon);
    Level& level = arena.level;
    // Five by five cells, three high. The walls go around the roof too: half a block is a gap for light.
    const int roof = Floor + 3;
    arena.fill(124, Floor, 124, 131, roof + 1, 131, Tile::rock->id);
    arena.fill(125, Floor, 125, 130, roof, 130, 0);
    const auto putRoof = [&](int tile, int data) {
        for (int x = 125; x < 130; ++x)
            for (int z = 125; z < 130; ++z)
                level.setTileAndDataNoUpdate(x, roof, z, tile, data);
        level.updateLights();
    };
    const auto skyLight = [&](int y) { return level.getLight(127, y, 127).sky; };

    const int slab = Tile::stoneSlabHalf->id, stairs = Tile::stairs_wood->id;
    struct Roof {
        int tile, data;
        bool isOpenToSky;
    };
    const Roof roofs[] = {
        {slab, 0, true},
        {slab, StoneSlabTile::TOP_SLOT_BIT, false},
        {stairs, StairTile::DIR_SOUTH, true},
        {stairs, StairTile::DIR_SOUTH | StairTile::UPSIDEDOWN_BIT, false},
    };
    for (const auto& [tile, data, isOpenToSky] : roofs) {
        CAPTURE(tile);
        CAPTURE(data);
        putRoof(tile, data);
        CHECK(skyLight(roof) == (isOpenToSky ? 15 : 0));
        CHECK(skyLight(roof - 1) == 0);
        CHECK_FALSE(level.canSeeSky(127, Floor, 127));

        putRoof(0, 0);
        CHECK(skyLight(roof - 1) == 15);
        CHECK(level.canSeeSky(127, Floor, 127));
    }

    // One slab in the upper half of its cell meets the edges of the others and leaves no gap
    putRoof(slab, 0);
    CHECK(skyLight(roof) == 15);
    level.setDataNoUpdate(127, roof, 127, StoneSlabTile::TOP_SLOT_BIT);
    level.updateLights();
    CHECK(skyLight(roof) == 0);
    CHECK(skyLight(roof - 1) == 0);

    // Beside a cell without a slab there is one
    level.setTileNoUpdate(126, roof, 127, 0);
    level.updateLights();
    CHECK(skyLight(roof) == 14);
    level.setTileAndDataNoUpdate(126, roof, 127, slab, 0);
    level.updateLights();
    CHECK(skyLight(roof) == 0);
}

TEST_CASE("a lamp does not shine through a floor of slabs") {
    MobArena arena(Midnight);
    Level& level = arena.level;
    // Two rooms, one above the other
    arena.fill(124, Floor, 124, 131, Floor + 8, 131, Tile::rock->id);
    arena.fill(125, Floor, 125, 130, Floor + 3, 130, 0);
    arena.fill(125, Floor + 3, 125, 130, Floor + 4, 130, Tile::stoneSlabHalf->id);
    arena.fill(125, Floor + 4, 125, 130, Floor + 7, 130, 0);
    level.setTileNoUpdate(127, Floor + 5, 127, Tile::lightGem->id);
    level.updateLights();
    CHECK(level.getLight(127, Floor + 4, 127).block == 14);
    CHECK(level.getLight(127, Floor + 3, 127).block == 13);
    CHECK(level.getLight(127, Floor + 2, 127).block == 0);

    // Only through a hole
    level.setTileNoUpdate(127, Floor + 3, 127, 0);
    level.updateLights();
    CHECK(level.getLight(127, Floor + 2, 127).block == 12);
}
