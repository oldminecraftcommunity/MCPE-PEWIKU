#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include "MobArena.h"
#include "client/renderer/surface/GroundBlend.h"
#include "client/renderer/surface/TerrainAtlas.h"
#include "world/Facing.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/tile/Tile.h"
#include "world/phys/Vec3.h"

namespace {

using Cover = GroundBlend::Cover;
using Shares = GroundBlend::Shares;
constexpr int Parts = GroundBlend::Parts;

// A field of one ground with air over it
class Field
{
public:
    static constexpr int X = 100, Y = 60, Z = 100;

    explicit Field(const Tile* ground) {
        for (int x = -5; x <= 5; ++x)
            for (int z = -5; z <= 5; ++z) {
                put(x, 0, z, ground->id);
                put(x, 1, z, 0);
                put(x, 2, z, 0);
            }
    }

    // From the middle of the field. Without the light, which takes time
    void put(int x, int y, int z, int id) {
        x += X;
        y += Y;
        z += Z;
        arena.level.getChunk(x >> 4, z >> 4)->getBlockData()[(x & 15) << 11 | (z & 15) << 7 | y] = (unsigned char)id;
    }

    std::vector<Cover> getCovers(int x, int z, int face = Facing::UP, bool isSpreading = true) {
        GroundBlend blend(&arena.level, isSpreading);
        return blend.getCovers(Tile::tiles[arena.level.getTile(X + x, Y, Z + z)], X + x, Y, Z + z, face);
    }

private:
    MobArena arena;
};

const Cover* find(const std::vector<Cover>& covers, const Tile* tile) {
    const auto cover = std::ranges::find(covers, tile, &Cover::tile);
    return cover == covers.end() ? nullptr : &*cover;
}

} // namespace

TEST_CASE("One ground spreads over the other, never both ways") {
    Field field(Tile::sand);
    for (int z = -5; z <= 5; ++z)
        for (int x = -5; x < 0; ++x)
            field.put(x, 0, z, Tile::grass->id);

    CHECK(field.getCovers(-1, 0).empty());
    const std::vector<Cover> covers = field.getCovers(0, 0);
    REQUIRE(covers.size() == 1);
    CHECK(covers[0].tile == Tile::grass);
    CHECK_FALSE(covers[0].isFringe);
    // All of the border is grass, and it gets thinner with the distance
    for (int j = 0; j <= Parts; ++j) {
        CHECK(covers[0].shares[0][j] == 1);
        for (int i = 1; i <= Parts; ++i)
            CHECK(covers[0].shares[i][j] < covers[0].shares[i - 1][j]);
    }
    CHECK(field.getCovers(2, 0).empty() == false); // As empty shares
    std::vector<GroundBlend::Piece> pieces;
    for (const Cover& cover : field.getCovers(2, 0)) {
        GroundBlend::cut(cover.shares, pieces);
        CHECK(pieces.empty());
    }
}

TEST_CASE("The shares of blocks next to each other meet without a step") {
    Field field(Tile::rock);
    for (const auto& [x, z] : {std::pair{-2, -1}, {-1, 1}, {1, -2}, {2, 2}, {0, 2}, {-2, 2}})
        field.put(x, 0, z, Tile::dirt->id);
    for (const auto& [x, z] : {std::pair{-3, 0}, {3, 1}, {1, 3}})
        field.put(x, 1, z, Tile::topSnow->id);

    for (Tile* tile : {Tile::dirt, Tile::snow})
        for (int x = -3; x < 3; ++x)
            for (int z = -3; z <= 3; ++z) {
                const std::vector<Cover> west = field.getCovers(x, z), east = field.getCovers(x + 1, z);
                const Cover *a = find(west, tile), *b = find(east, tile);
                if (!a || !b) continue;
                for (int j = 0; j <= Parts; ++j)
                    CHECK(a->shares[Parts][j] == doctest::Approx(b->shares[0][j]));
            }
}

TEST_CASE("A single block of ground stays in sight, and ores are never covered") {
    Field field(Tile::grass);
    for (Tile* tile : {Tile::sand, Tile::dirt, Tile::gravel, Tile::rock}) {
        field.put(0, 0, 0, tile->id);
        const std::vector<Cover> covers = field.getCovers(0, 0);
        REQUIRE(covers.size() == 1);
        CHECK(covers[0].shares[Parts / 2][Parts / 2] < 0.1f);
        CHECK(covers[0].shares[0][Parts / 2] == 1);
    }
    field.put(0, 0, 0, Tile::coalOre->id);
    CHECK(field.getCovers(0, 0).empty());
}

TEST_CASE("What is covered does not spread") {
    Field field(Tile::sand);
    field.put(-1, 0, 0, Tile::grass->id);
    CHECK(find(field.getCovers(0, 0), Tile::grass));
    field.put(-1, 1, 0, Tile::rock->id);
    CHECK_FALSE(find(field.getCovers(0, 0), Tile::grass));
}

TEST_CASE("Snow lies round the corner of a terrace") {
    Field field(Tile::grass);
    // Snow everywhere but on the block in the middle, and nothing to its south and east
    for (int x = -5; x <= 5; ++x)
        for (int z = -5; z <= 5; ++z) {
            if (x > 0 || z > 0)
                field.put(x, 0, z, 0);
            else if (x != 0 || z != 0)
                field.put(x, 1, z, Tile::topSnow->id);
        }
    const std::vector<Cover> covers = field.getCovers(0, 0);
    REQUIRE(covers.size() == 1);
    CHECK(covers[0].tile == Tile::snow);
    const Shares& shares = covers[0].shares;
    CHECK(shares[0][0] == 1);
    CHECK(shares[Parts][Parts] < 0.05f);
    // As far along the sides as across the block
    CHECK(shares[Parts][0] == shares[0][Parts]);
    const int diagonal = static_cast<int>(std::lround(Parts / std::sqrt(2.0f)));
    CHECK(shares[diagonal][diagonal] == doctest::Approx(shares[Parts][0]).epsilon(0.2));
}

TEST_CASE("The fringe on a side goes on what lies on the top of the block") {
    Field field(Tile::grass);
    for (int x = -5; x <= 5; ++x)
        field.put(x, 0, 1, 0);

    std::vector<Cover> covers = field.getCovers(0, 0, Facing::SOUTH);
    REQUIRE(covers.size() == 1);
    CHECK(covers[0].texture == TerrainAtlas::GrassFringe);
    CHECK(covers[0].isFringe);

    // Snow to the west lies on a part of the top and of the fringe
    field.put(-1, 1, 0, Tile::topSnow->id);
    const std::vector<Cover> top = field.getCovers(0, 0);
    REQUIRE(top.size() == 1);
    covers = field.getCovers(0, 0, Facing::SOUTH);
    REQUIRE(covers.size() == 2);
    CHECK(covers[1].texture == TerrainAtlas::SnowFringe);
    for (int i = 0; i <= Parts; ++i)
        for (int j = 0; j <= Parts; ++j)
            CHECK(covers[1].shares[i][j] == top[0].shares[i][Parts]);

    // Under snow the side has its own picture
    CHECK(field.getCovers(-1, 0, Facing::SOUTH).empty());

    // Grass that spreads over sand hangs over its side too
    field.put(0, 0, 0, Tile::sand->id);
    field.put(-1, 1, 0, 0);
    covers = field.getCovers(0, 0, Facing::SOUTH);
    const auto fringe = std::ranges::find_if(covers, &Cover::isFringe);
    REQUIRE(fringe != covers.end());
    CHECK(fringe->shares[0][0] == 1);
    CHECK(fringe->shares[Parts / 2][0] < 1);
}

TEST_CASE("With the blending off only the fringe of the grass is left") {
    Field field(Tile::grass);
    field.put(0, 0, 0, Tile::sand->id);
    field.put(1, 1, 1, Tile::topSnow->id);
    for (int face = 0; face < 6; ++face)
        CHECK(field.getCovers(0, 0, face, false).empty());
    CHECK(field.getCovers(0, 1, Facing::UP, false).empty());
    CHECK(field.getCovers(0, 1, Facing::EAST, false).size() == 1);
}

TEST_CASE("A side is cut into few pieces that follow its shares") {
    const auto at = [](int i, int j) { return Vec3(i / (float)Parts, j / (float)Parts, 0); };
    std::vector<GroundBlend::Piece> pieces;
    Shares shares{};
    GroundBlend::cut(shares, pieces);
    CHECK(pieces.empty());

    // A straight change needs one piece, a round one needs more
    for (int i = 0; i <= Parts; ++i)
        for (int j = 0; j <= Parts; ++j)
            shares[i][j] = at(i, j).x;
    GroundBlend::cut(shares, pieces);
    CHECK(pieces.size() == 1);

    for (int i = 0; i <= Parts; ++i)
        for (int j = 0; j <= Parts; ++j)
            shares[i][j] = (std::max)(1 - at(i, j).length(), 0.0f);
    GroundBlend::cut(shares, pieces);
    CHECK(pieces.size() > 1);
    int covered[Parts][Parts] = {};
    for (const GroundBlend::Piece& piece : pieces)
        for (int i = piece.i0; i < piece.i1; ++i)
            for (int j = piece.j0; j < piece.j1; ++j)
                ++covered[i][j];
    for (int i = 0; i < Parts; ++i)
        for (int j = 0; j < Parts; ++j) {
            const float largest = (std::max)({shares[i][j], shares[i + 1][j], shares[i][j + 1], shares[i + 1][j + 1]});
            CHECK(covered[i][j] <= 1);
            if (largest > 0.05f) CHECK(covered[i][j] == 1);
        }
}
