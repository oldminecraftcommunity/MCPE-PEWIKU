#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include "TestWorld.h"
#include "client/renderer/SideLight.h"
#include "util/Random.h"
#include "world/Facing.h"
#include "world/level/Level.h"
#include "world/level/LevelSource.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"

namespace {

// Air and full light where nothing was put
class Cells : public LevelSource {
public:
    static const int Size = 12;

    struct Cell {
        int tile = 0, data = 0;
        CellLight light = CellLight(0, 15);
    };

    Cells() : cells_(Size * Size * Size) {}

    Cell& at(int x, int y, int z) { return cells_[(x * Size + y) * Size + z]; }

    int getTile(int x, int y, int z) override { return at(x, y, z).tile; }
    bool isEmptyTile(int x, int y, int z) override { return getTile(x, y, z) == 0; }
    int getData(int x, int y, int z) override { return at(x, y, z).data; }
    const Material* getMaterial(int x, int y, int z) override {
        return isEmptyTile(x, y, z) ? Material::air : Tile::tiles[getTile(x, y, z)]->material;
    }
    bool isSolidRenderTile(int x, int y, int z) override {
        return !isEmptyTile(x, y, z) && Tile::tiles[getTile(x, y, z)]->isSolidRender();
    }
    bool isSolidBlockingTile(int x, int y, int z) override { return isSolidRenderTile(x, y, z); }
    Biome* getBiome(int, int) override { return nullptr; }

protected:
    CellLight getLightInCell(int x, int y, int z) override { return at(x, y, z).light; }

private:
    std::vector<Cell> cells_;
};

void putFloor(Cells& cells) {
    for (int x = 0; x < Cells::Size; ++x)
        for (int z = 0; z < Cells::Size; ++z)
            cells.at(x, 4, z).tile = Tile::rock->id;
}

// The darkest corner of the floor next to the tile
float shadeBeside(Tile* tile, int data = 0) {
    Cells cells;
    putFloor(cells);
    cells.at(6, 5, 5).tile = tile->id;
    cells.at(6, 5, 5).data = data;
    float darkest = 1;
    for (int dx = -1; dx <= 1; dx += 2) {
        SideLight side;
        side.calculate(&cells, Tile::rock, 6 + dx, 4, 5, Facing::UP, 1);
        for (int z = 5; z <= 6; ++z)
            darkest = (std::min)(darkest, side.at(dx < 0 ? 6.f : 7.f, 5, static_cast<float>(z)).shade);
    }
    return darkest;
}

} // namespace

TEST_CASE("Full blocks shade the floor beside them") {
    initWorldStatics();
    const float full = shadeBeside(Tile::rock);
    CHECK(full == doctest::Approx(0.8f));

    Tile* const others[] = {Tile::thinGlass, Tile::ladder, Tile::torch, Tile::tallgrass, Tile::calmWater};
    for (Tile* tile : others) {
        CAPTURE(tile->id);
        CHECK(shadeBeside(tile) == 1.f);
    }
}

TEST_CASE("Light and shade of a floor have no seams") {
    initWorldStatics();
    Tile* const tiles[] = {Tile::rock, Tile::fence, Tile::glass, Tile::topSnow, Tile::stoneSlabHalf, Tile::stairs_wood, Tile::chest,
        Tile::cactus, Tile::door_wood, Tile::torch};
    Random random(7);
    float largest = 0;
    for (int round = 0; round < 500; ++round) {
        Cells cells;
        putFloor(cells);
        for (int x = 2; x < 10; ++x)
            for (int z = 2; z < 10; ++z) {
                Cells::Cell& cell = cells.at(x, 5, z);
                if (random.nextInt(2) == 0) cell.tile = tiles[random.nextInt(10)]->id;
                cell.data = random.nextInt(4);
                cell.light = CellLight(static_cast<float>(random.nextInt(16)), static_cast<float>(random.nextInt(16)));
            }
        SideLight a, b;
        a.calculate(&cells, Tile::rock, 5, 4, 5, Facing::UP, 1);
        b.calculate(&cells, Tile::rock, 6, 4, 5, Facing::UP, 1);
        // Both sides have to be in the open
        if (cells.isSolidRenderTile(5, 5, 5) || cells.isSolidRenderTile(6, 5, 5)) continue;
        for (float z = 5; z <= 6; z += 0.25f) {
            const SideLight::Point left = a.at(6, 5, z), right = b.at(6, 5, z);
            largest = (std::max)(largest, std::fabs(left.shade - right.shade));
            largest = (std::max)(largest, std::fabs(left.light.sky - right.light.sky) + std::fabs(left.light.block - right.light.block));
        }
    }
    CHECK(largest < 0.0001f);
}

TEST_CASE("A side light without a calculation has no shade") {
    const SideLight::Point point = SideLight().at(3, 4, 5);
    CHECK(point.shade == 1);
    CHECK(point.light.sky == 0);
    CHECK(point.light.block == 0);
}
