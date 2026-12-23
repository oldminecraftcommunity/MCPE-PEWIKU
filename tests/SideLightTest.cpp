#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include "client/renderer/SideLight.h"
#include "util/Random.h"
#include "world/Facing.h"
#include "world/level/CellParts.h"
#include "world/level/Level.h"
#include "world/level/LevelSource.h"
#include "world/level/material/Material.h"
#include "world/level/tile/StairTile.h"
#include "world/level/tile/StoneSlabTile.h"
#include "world/level/tile/Tile.h"

namespace {

// Air and full light where nothing was put
class Cells : public LevelSource
{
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
    CellLight getLight(int x, int y, int z) override { return at(x, y, z).light; }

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

// Between a side at x = 5 and the next one along the axis x, both at z = 5
float getSeam(const SideLight& a, const SideLight& b, float y) {
    float largest = 0;
    for (float z = 5; z <= 6; z += 0.25f) {
        const SideLight::Point left = a.at(6, y, z), right = b.at(6, y, z);
        largest = (std::max)(largest, std::fabs(left.shade - right.shade));
        largest = (std::max)(largest, std::fabs(left.light.sky - right.light.sky) +
                                          std::fabs(left.light.block - right.light.block));
    }
    return largest;
}

} // namespace

TEST_CASE("Blocks of all shapes shade the floor beside them") {
    const float full = shadeBeside(Tile::rock);
    CHECK(full == doctest::Approx(0.8f));

    Tile* const casters[] = {
        Tile::fence,       Tile::fenceGate,    Tile::glass,    Tile::trapdoor, Tile::topSnow,   Tile::stoneSlabHalf,
        Tile::stairs_wood, Tile::stairs_stone, Tile::chest,    Tile::bed,      Tile::door_wood, Tile::door_iron,
        Tile::cactus,      Tile::sign,         Tile::wallSign, Tile::farmland,
    };
    for (Tile* tile : casters) {
        CAPTURE(tile->id);
        const float shade = shadeBeside(tile, tile == Tile::wallSign ? 4 : 0);
        CHECK(shade < 0.97f);
        CHECK(shade >= full - 0.001f);
    }

    Tile* const others[] = {Tile::thinGlass, Tile::ladder, Tile::torch, Tile::tallgrass, Tile::calmWater};
    for (Tile* tile : others) {
        CAPTURE(tile->id);
        CHECK(shadeBeside(tile) == 1.f);
    }
}

TEST_CASE("Light and shade of a floor have no seams") {
    Tile* const tiles[] = {
        Tile::rock,        Tile::fence, Tile::glass,  Tile::topSnow,   Tile::stoneSlabHalf,
        Tile::stairs_wood, Tile::chest, Tile::cactus, Tile::door_wood, Tile::torch,
    };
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
        // Both sides have to be in the open, in one room
        if (cells.isSolidRenderTile(5, 5, 5) || cells.isSolidRenderTile(6, 5, 5)) continue;
        if (CellParts::coverSide(cells.getFilledParts(5, 5, 5), cells.getFilledParts(6, 5, 5), Facing::EAST)) continue;
        largest = (std::max)(largest, getSeam(a, b, 5));
    }
    CHECK(largest < 0.0001f);
}

TEST_CASE("Light and shade have no seams on a surface inside its cells") {
    Tile* const tiles[] = {Tile::rock, Tile::fence, Tile::stoneSlabHalf, Tile::stairs_wood, Tile::torch};
    struct Surface {
        Tile* tile;
        int data, face;
        float depth;
    };
    const Surface surfaces[] = {
        {Tile::stoneSlabHalf, 0, Facing::UP, 0.5f},
        {Tile::stoneSlabHalf, StoneSlabTile::TOP_SLOT_BIT, Facing::DOWN, 0.5f},
        {Tile::calmWater, 0, Facing::UP, 8 / 9.f},
        {Tile::topSnow, 0, Facing::UP, 0.125f},
    };
    Random random(7);
    for (const Surface& surface : surfaces) {
        CAPTURE(surface.tile->id);
        CAPTURE(surface.face);
        float largest = 0;
        for (int round = 0; round < 500; ++round) {
            Cells cells;
            for (int x = 2; x < 10; ++x)
                for (int z = 2; z < 10; ++z) {
                    cells.at(x, 5, z).tile = surface.tile->id;
                    cells.at(x, 5, z).data = surface.data;
                    Cells::Cell& front = cells.at(x, 5 + Facing::STEP_Y[surface.face], z);
                    if (random.nextInt(2) == 0) front.tile = tiles[random.nextInt(5)]->id;
                    front.data = random.nextInt(8);
                    for (Cells::Cell* cell : {&cells.at(x, 5, z), &front})
                        cell->light =
                            CellLight(static_cast<float>(random.nextInt(16)), static_cast<float>(random.nextInt(16)));
                }
            SideLight a, b;
            a.calculate(&cells, surface.tile, 5, 5, 5, surface.face, surface.depth);
            b.calculate(&cells, surface.tile, 6, 5, 5, surface.face, surface.depth);
            largest = (std::max)(largest, getSeam(a, b, 5 + surface.depth));
        }
        CHECK(largest < 0.0001f);
    }
}

TEST_CASE("The light of a ceiling of slabs changes evenly over a wall") {
    // A room to the east of the wall at x = 5. Its slabs lie on the wall, so there is a gap above it
    Cells cells;
    for (int x = 0; x < Cells::Size; ++x)
        for (int z = 0; z < Cells::Size; ++z) {
            Cells::Cell& slab = cells.at(x, 6, z);
            slab.tile = Tile::stoneSlabHalf->id;
            slab.data = StoneSlabTile::TOP_SLOT_BIT;
            slab.light = CellLight(0, x < 6 ? 14.f : 12.f);
            cells.at(x, 5, z).light = CellLight(0, x < 5 ? 15.f : 11.f);
        }
    for (int z = 0; z < Cells::Size; ++z)
        cells.at(5, 5, z).tile = Tile::rock->id;

    SideLight wall, room;
    wall.calculate(&cells, Tile::stoneSlabHalf, 5, 6, 5, Facing::DOWN, 0.5f);
    room.calculate(&cells, Tile::stoneSlabHalf, 6, 6, 5, Facing::DOWN, 0.5f);
    CHECK(getSeam(wall, room, 6.5f) == 0);
    // Half of it is the light between the slabs and half that below them, without the inside of the wall
    CHECK(wall.at(6, 6.5f, 5.5f).light.sky == doctest::Approx((13 + 11) / 2.f));
    CHECK(wall.at(5, 6.5f, 5.5f).light.sky == doctest::Approx((14 + 15) / 2.f));
    CHECK(room.at(7, 6.5f, 5.5f).light.sky == doctest::Approx((12 + 11) / 2.f));
}

TEST_CASE("A block over water leaves no square on it") {
    Cells cells;
    for (int x = 0; x < Cells::Size; ++x)
        for (int z = 0; z < Cells::Size; ++z) {
            cells.at(x, 5, z).tile = Tile::calmWater->id;
            cells.at(x, 5, z).light = CellLight(0, 12);
        }
    cells.at(5, 6, 5).tile = Tile::rock->id;
    cells.at(5, 6, 5).light = CellLight();
    cells.at(5, 5, 5).light = CellLight(0, 9);

    SideLight under, beside;
    under.calculate(&cells, Tile::calmWater, 5, 5, 5, Facing::UP, 8 / 9.f);
    beside.calculate(&cells, Tile::calmWater, 6, 5, 5, Facing::UP, 8 / 9.f);
    CHECK(getSeam(under, beside, 5 + 8 / 9.f) == 0);
    CHECK(under.at(5.5f, 5 + 8 / 9.f, 5.5f).light.sky > 14.5f);
}

TEST_CASE("The shape of a tile is the same after the shade around it") {
    Cells cells;
    putFloor(cells);
    cells.at(6, 5, 5).tile = cells.at(5, 5, 5).tile = Tile::stairs_wood->id;
    StairTile* stairs = static_cast<StairTile*>(Tile::stairs_wood);
    stairs->setBaseShape(&cells, 5, 5, 5);
    SideLight side;
    side.calculate(&cells, stairs, 5, 5, 5, Facing::UP, 0.5f);
    CHECK(stairs->yy1 == 0.5f);
    CHECK(side.at(5, 5.5f, 5).light.sky > 14.9f);
}

TEST_CASE("The light on a wall is that of its own side of a roof") {
    const int upperSlab = StoneSlabTile::TOP_SLOT_BIT, upsideDown = StairTile::UPSIDEDOWN_BIT;
    struct Roof {
        Tile* tile;
        int data;
        bool isOpenToSky;
    };
    const Roof roofs[] = {
        {Tile::stoneSlabHalf, 0, true},
        {Tile::stoneSlabHalf, upperSlab, false},
        {Tile::stairs_wood, StairTile::DIR_SOUTH, true},
        {Tile::stairs_wood, StairTile::DIR_SOUTH | upsideDown, false},
    };
    for (const Roof& roof : roofs) {
        CAPTURE(roof.tile->id);
        CAPTURE(roof.data);
        // A wall along x = 4, a dark room to the east of it under a roof at y = 6
        Cells cells;
        for (int z = 0; z < Cells::Size; ++z) {
            for (int y = 0; y < Cells::Size; ++y)
                cells.at(4, y, z).tile = Tile::rock->id;
            for (int x = 5; x < Cells::Size; ++x) {
                for (int y = 0; y < 6; ++y)
                    cells.at(x, y, z).light = CellLight();
                Cells::Cell& cell = cells.at(x, 6, z);
                cell.tile = roof.tile->id;
                cell.data = roof.data;
                cell.light = CellLight(0, roof.isOpenToSky ? 15.f : 0.f);
            }
        }
        SideLight below, above;
        below.calculate(&cells, Tile::rock, 4, 5, 5, Facing::EAST, 1);
        above.calculate(&cells, Tile::rock, 4, 7, 5, Facing::EAST, 1);
        for (float z = 5; z <= 6; z += 0.5f) {
            CHECK(below.at(5, 6, z).light.sky == 0);
            CHECK(above.at(5, 7, z).light.sky == 15);
        }
    }
}

TEST_CASE("A side light without a calculation has no shade") {
    const SideLight::Point point = SideLight().at(3, 4, 5);
    CHECK(point.shade == 1);
    CHECK(point.light.sky == 0);
    CHECK(point.light.block == 0);
}
