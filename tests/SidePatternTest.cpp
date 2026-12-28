#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <tuple>
#include <vector>

#include "SharedConstants.h"
#include "TestWorld.h"
#include "client/renderer/surface/SidePattern.h"
#include "client/renderer/surface/SidePicture.h"
#include "client/renderer/surface/TerrainAtlas.h"
#include "server/ServerLevel.h"
#include "world/Facing.h"
#include "world/level/LevelSettings.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/tile/Tile.h"

namespace {

using Corners = std::array<SideCorner, 4>;
constexpr int Y = 100;

// The south side of a block, or its lower part. turn: by how many corners the picture is turned
Corners makeSide(int x, int y, int z, int tile, float top = 1, int turn = 0) {
    const float left = tile % 16 * 16 / 256.0f, above = tile / 16 * 16 / 256.0f;
    const auto toPlace = [](float first, float pixel) { return first + (std::min)(pixel, 15.99f) / 256; };
    constexpr float Places[4][2] = {{0, 1}, {0, 0}, {1, 0}, {1, 1}};
    Corners corners;
    for (int i = 0; i < 4; ++i) {
        const auto [across, up] = Places[i];
        const auto [u, v] = Places[(i + turn) % 4];
        corners[i] = {x + across, y + up * top, z + 1.0f, toPlace(left, u * 16), toPlace(above, (1 - v * top) * 16)};
    }
    return corners;
}

float getArea(const SideCorner* q) {
    float area = 0;
    for (int i = 0; i < 4; ++i)
        area += (q[i].x * q[(i + 1) % 4].y - q[(i + 1) % 4].x * q[i].y) / 2;
    return std::fabs(area);
}

struct Fixture {
    MemoryLevelStorage storage;
    ServerLevel level{
        &storage, "side-pattern", LevelSettings(314, GameType::Creative), SharedConstants::GeneratorVersion
    };
    SidePattern pattern{&level};

    // Whether the frame of glass is drawn at this pixel of its south side
    bool hasFrame(int x, int y, int z, int column, int row) {
        const Corners corners = makeSide(x, y, z, 49);
        const auto& parts = pattern.getParts(Tile::glass, x, y, z, Facing::SOUTH, SidePicture(corners.data()));
        return std::ranges::any_of(parts, [&](const SidePattern::Part& part) {
            const auto [left, top, right, bottom] = part.pixels;
            return column >= left && column < right && row >= top && row < bottom;
        });
    }
};

} // namespace

TEST_CASE("Parts of a side fill it, however its picture is turned") {
    for (int turn = 0; turn < 4; ++turn) {
        CAPTURE(turn);
        const Corners corners = makeSide(3, 5, 7, 49, 1, turn);
        const SidePicture picture(corners.data());
        CHECK(picture.getTile() == 49);

        std::array<SideCorner, 4> whole;
        REQUIRE(picture.cut({0, 0, 16, 16}, whole.data()));
        for (int i = 0; i < 4; ++i) {
            CHECK(whole[i].x == doctest::Approx(corners[i].x));
            CHECK(whole[i].y == doctest::Approx(corners[i].y));
            CHECK(whole[i].u == doctest::Approx(corners[i].u));
            CHECK(whole[i].v == doctest::Approx(corners[i].v));
        }

        float area = 0;
        for (int top = 0; top < 16; top += 4)
            for (int left = 0; left < 16; left += 4) {
                std::array<SideCorner, 4> part;
                REQUIRE(picture.cut({left, top, left + 4, top + 4}, part.data()));
                area += getArea(part.data());
                for (const SideCorner& corner : part)
                    CHECK(corner.z == 8);
            }
        CHECK(area == doctest::Approx(1));
    }
}

TEST_CASE("A low side shows only the lower part of its picture") {
    const Corners corners = makeSide(0, 0, 0, 7, 0.5f);
    const SidePicture picture(corners.data());
    std::array<SideCorner, 4> part;
    CHECK_FALSE(picture.cut({0, 0, 16, 8}, part.data()));
    REQUIRE(picture.cut({0, 4, 16, 12}, part.data()));
    CHECK(getArea(part.data()) == doctest::Approx(0.25f));
}

TEST_CASE("Glass has a frame only where it ends") {
    Fixture f;
    const int glass = Tile::glass->id;
    for (int x = 98; x < 106; ++x)
        for (int z = 98; z < 106; ++z)
            for (int y = Y - 2; y < Y + 5; ++y)
                f.level.setTile(x, y, z, 0);

    // Three of a square, and one next to them
    f.level.setTile(100, Y, 100, glass);
    CHECK(f.hasFrame(100, Y, 100, 0, 8));
    CHECK(f.hasFrame(100, Y, 100, 15, 8));
    CHECK(f.hasFrame(100, Y, 100, 8, 0));
    CHECK(f.hasFrame(100, Y, 100, 8, 15));

    f.level.setTile(101, Y, 100, glass);
    CHECK_FALSE(f.hasFrame(100, Y, 100, 15, 8));
    CHECK_FALSE(f.hasFrame(101, Y, 100, 0, 8));
    CHECK(f.hasFrame(101, Y, 100, 15, 8));

    // The inner corner stays
    f.level.setTile(100, Y + 1, 100, glass);
    CHECK_FALSE(f.hasFrame(100, Y, 100, 8, 0));
    CHECK(f.hasFrame(100, Y, 100, 15, 0));
    f.level.setTile(101, Y + 1, 100, glass);
    CHECK_FALSE(f.hasFrame(100, Y, 100, 15, 0));

    // Where glass stands before the next block, this side ends
    f.level.setTile(101, Y, 101, glass);
    CHECK(f.hasFrame(100, Y, 100, 15, 8));
}

TEST_CASE("A brick has one tone, also across two blocks") {
    Fixture f;
    // By picture: the size of its bricks, and which rows (even or odd) cross the border of blocks
    struct Kind {
        int tile, length, height, acrossRow;
    };
    for (const auto [tile, length, height, acrossRow] : {Kind{7, 8, 4, 0}, Kind{54, 16, 8, 1}}) {
        CAPTURE(tile);
        // The tone of every pixel of a wall of 4 by 4 blocks
        std::map<std::pair<int, int>, std::array<float, 3>> wall;
        for (int x = 0; x < 4; ++x)
            for (int y = 0; y < 4; ++y) {
                const Corners corners = makeSide(x, y, 0, tile);
                const SidePicture picture(corners.data());
                int pixels = 0;
                for (const auto& [part, tone] : f.pattern.getParts(Tile::rock, x, y, 0, Facing::SOUTH, picture))
                    for (int row = part.top; row < part.bottom; ++row)
                        for (int column = part.left; column < part.right; ++column, ++pixels)
                            wall[{x * 16 + column, y * 16 + 15 - row}] = tone;
                CHECK(pixels == 256);
            }
        std::map<std::array<float, 3>, int> tones;
        for (int up = 0; up < 64; up += height) {
            const int row = (15 - up % 16) / height;
            const int shift = row % 2 == acrossRow ? length / 2 : 0;
            for (int left = shift; left + length <= 64; left += length) {
                const auto tone = wall.at({left, up});
                ++tones[tone];
                for (int i = 0; i < length; ++i)
                    for (int j = 0; j < height; ++j)
                        REQUIRE(wall.at({left + i, up + j}) == tone);
            }
        }
        CHECK(tones.size() > 20);
        for (const auto& [tone, count] : tones) {
            CHECK(tone[0] > 0.7f);
            CHECK(tone[0] <= 1);
        }
    }
}
