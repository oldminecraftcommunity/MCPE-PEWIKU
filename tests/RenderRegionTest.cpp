#include <doctest/doctest.h>

#include <algorithm>
#include <iterator>
#include <vector>

#include "MobArena.h"
#include "client/renderer/RenderRegion.h"
#include "util/Random.h"
#include "world/Facing.h"
#include "world/level/LevelConstants.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/tile/LeafTile.h"
#include "world/level/tile/Tile.h"

namespace {

// Without the light, which takes time
void put(Level& level, int x, int y, int z, int id) {
    level.getChunk(x >> 4, z >> 4)->getBlockData()[(x & 15) << 11 | (z & 15) << 7 | y] = (unsigned char)id;
}

// A block and its six neighbours
class Cross
{
public:
    explicit Cross(const Tile* tile) {
        setMiddle(tile);
        surround(tile);
    }

    void setMiddle(const Tile* tile) { put(arena.level, X, Y, Z, tile->id); }
    void setNeighbour(int face, int id) {
        put(arena.level, X + Facing::STEP_X[face], Y + Facing::STEP_Y[face], Z + Facing::STEP_Z[face], id);
    }
    void surround(const Tile* tile) {
        for (int face = 0; face < 6; ++face)
            setNeighbour(face, tile->id);
    }

    bool isHidden() { return RenderRegion(&arena.level, X - 1, Y - 1, Z - 1, 3).isHidden(X, Y, Z); }
    int countDrawnSides(Tile* tile) {
        RenderRegion region(&arena.level, X - 1, Y - 1, Z - 1, 3);
        tile->updateShape(&region, X, Y, Z);
        int count = 0;
        for (int face = 0; face < 6; ++face)
            count += tile->shouldRenderFace(
                &region, X + Facing::STEP_X[face], Y + Facing::STEP_Y[face], Z + Facing::STEP_Z[face], face
            );
        return count;
    }

private:
    static constexpr int X = 100, Y = 60, Z = 100;

    MobArena arena;
};

} // namespace

TEST_CASE("A render region has the same blocks as its level") {
    struct Corner {
        int x, y, z;
    };
    constexpr int ChunkSize = 16;
    // One block around the chunk is copied, the next one is not
    constexpr int Margin = 2;

    MobArena arena;
    std::vector<int> ids = {0};
    for (const Tile* tile : Tile::tiles)
        if (tile) ids.push_back(tile->id);
    Random random(1);

    // The first two are at the borders of the world
    for (const Corner& corner : {Corner{0, 0, 0}, Corner{240, 112, 240}, Corner{128, 64, 48}}) {
        const int x0 = corner.x - Margin, y0 = corner.y - Margin, z0 = corner.z - Margin;
        const int x1 = corner.x + ChunkSize + Margin, y1 = corner.y + ChunkSize + Margin,
                  z1 = corner.z + ChunkSize + Margin;
        for (int x = (std::max)(x0, 0); x < (std::min)(x1, LEVEL_WIDTH); ++x)
            for (int z = (std::max)(z0, 0); z < (std::min)(z1, LEVEL_DEPTH); ++z)
                for (int y = 0; y < LEVEL_HEIGHT; ++y)
                    put(arena.level, x, y, z, ids[random.nextInt((int)ids.size())]);

        RenderRegion region(&arena.level, corner.x - 1, corner.y - 1, corner.z - 1, ChunkSize + 2);
        int differences = 0;
        for (int x = x0; x < x1; ++x)
            for (int y = y0; y < y1; ++y)
                for (int z = z0; z < z1; ++z)
                    if (region.getTile(x, y, z) != arena.level.getTile(x, y, z)) ++differences;
        CHECK(differences == 0);
    }
}

TEST_CASE("An opaque block between opaque ones is hidden and has no side to draw") {
    Cross cross(Tile::rock);
    std::vector<Tile*> tiles;
    std::ranges::copy_if(Tile::tiles, std::back_inserter(tiles), [](Tile* tile) { return tile && tile->isOpaque(); });
    CHECK(tiles.size() > 20);

    for (const Tile* around : tiles) {
        cross.surround(around);
        for (Tile* tile : tiles) {
            CAPTURE(around->id);
            CAPTURE(tile->id);
            cross.setMiddle(tile);
            CHECK(cross.isHidden());
            CHECK(cross.countDrawnSides(tile) == 0);
            // Other shapes could stick out of their cell
            const int shape = tile->getRenderShape();
            CHECK((shape == Tile::SHAPE_BLOCK || shape == Tile::SHAPE_INVISIBLE));
        }
    }
}

TEST_CASE("One neighbour that is not opaque shows a block") {
    for (const int id :
         {0, Tile::glass->id, Tile::ice->id, Tile::stoneSlabHalf->id, Tile::water->id, Tile::topSnow->id}) {
        CAPTURE(id);
        for (int face = 0; face < 6; ++face) {
            Cross cross(Tile::rock);
            CHECK(cross.isHidden());
            cross.setNeighbour(face, id);
            CHECK_FALSE(cross.isHidden());
        }
    }
}

TEST_CASE("Ice shows the face of the shore but hides the face of adjacent ice") {
    Cross cross(Tile::rock);
    for (int face = 0; face < 6; ++face) {
        CAPTURE(face);
        cross.setNeighbour(face, Tile::ice->id);
        for (Tile* tile : {Tile::sand, Tile::dirt, Tile::rock}) {
            CAPTURE(tile->id);
            cross.setMiddle(tile);
            CHECK(cross.countDrawnSides(tile) == 1);
        }
        cross.setMiddle(Tile::ice);
        CHECK(cross.countDrawnSides(Tile::ice) == 0);
        cross.setNeighbour(face, Tile::rock->id);
    }
}

TEST_CASE("Only leaves without holes hide a block") {
    Cross cross(Tile::rock);
    cross.surround(Tile::leaves);
    const int texture = Tile::leaves->tex;
    Tile::leaves->setFancy(true);
    CHECK_FALSE(cross.isHidden());
    Tile::leaves->setFancy(false);
    CHECK(cross.isHidden());
    Tile::leaves->tex = texture;
}
