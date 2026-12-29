#include <doctest/doctest.h>

#include <algorithm>
#include <vector>

#include "MobArena.h"
#include "VertexRecorder.h"
#include "client/renderer/TileRenderer.h"
#include "client/renderer/surface/ColdMap.h"
#include "client/renderer/surface/TerrainAtlas.h"
#include "client/renderer/surface/TileMargins.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/tile/Tile.h"

namespace {

using VertexRecorder::Vertex;
constexpr int X = 100, Y = 60, Z = 100;

// A block with others around it, without the light, which takes time
class Scene
{
public:
    static constexpr int Kinds = 5;

    Scene() : cold(&arena.level) {}

    void build(int id, int data, int kind) {
        for (int x = -3; x <= 3; ++x)
            for (int z = -3; z <= 3; ++z) {
                put(x, -1, z, (kind == 4 && x > 0 ? Tile::sand : (Tile*)Tile::grass)->id);
                for (int y = 0; y < 3; ++y)
                    put(x, y, z, 0);
            }
        switch (kind) {
        case 1: // What burns and holds
            put(-1, 0, 0, Tile::wood->id);
            put(0, 1, 0, Tile::wood->id);
            put(0, 0, 1, Tile::wood->id);
            put(0, -1, 0, 0);
            break;
        case 2: // More of the same
            put(1, 0, 0, id, data);
            put(0, 0, -1, id, data);
            put(0, 1, 0, id, data);
            break;
        case 3: // Water and a low block
            put(1, 0, 0, Tile::calmWater->id);
            put(0, 0, 1, Tile::stoneSlabHalf->id);
            put(-1, 0, 0, id, (data + 1) & 15);
            break;
        case 4: // Grounds that spread
            put(0, 0, 1, id, data);
            put(0, 1, -1, Tile::topSnow->id);
            put(0, 0, -1, Tile::dirt->id);
            break;
        }
        put(0, 0, 0, id, data);
    }

    // As the chunks are drawn, with what lies over the sides
    std::vector<Vertex> drawInChunk(Tile* tile) {
        TileRenderer renderer(&arena.level, &cold, true);
        renderer.tesselateInWorld(tile, X, Y, Z);
        for (const SideVertex& vertex : renderer.getCovers())
            vertex.put();
        return VertexRecorder::take();
    }

    std::vector<Vertex> drawCracks(Tile* tile) {
        TileRenderer renderer(&arena.level);
        renderer.tesselateInWorld(tile, X, Y, Z, 15 * 16);
        return VertexRecorder::take();
    }

private:
    void put(int x, int y, int z, int id, int data = 0) {
        x += X;
        y += Y;
        z += Z;
        LevelChunk* chunk = arena.level.getChunk(x >> 4, z >> 4);
        chunk->getBlockData()[(x & 15) << 11 | (z & 15) << 7 | y] = (unsigned char)id;
        chunk->data.set(x & 15, y, z & 15, data);
    }

    MobArena arena;
    ColdMap cold;
};

std::vector<Vertex> drawInHand(Tile* tile, int data) {
    TileRenderer renderer;
    renderer.renderTile(tile, data);
    renderer.renderGuiTile(tile, data, 1, 1);
    return VertexRecorder::take();
}

// How many sides show a part of another picture. cell: of the texture, with the margin on both sides of the picture
int countStrays(const std::vector<Vertex>& vertices, int cell, int margin) {
    using TerrainAtlas::Columns;
    constexpr float Tolerance = 0.005f;
    int count = 0;
    for (std::size_t i = 0; i < vertices.size(); i += 4) {
        const Vertex* side = &vertices[i];
        float middleU = 0, middleV = 0;
        for (int k = 0; k < 4; ++k) {
            middleU += side[k].u / 4;
            middleV += side[k].v / 4;
        }
        int column = static_cast<int>(middleU * Columns), row = static_cast<int>(middleV * Columns), size = 1;
        if (TerrainAtlas::isFlowing(row * Columns + column)) {
            column &= ~1;
            row &= ~1;
            size = 2;
        }
        const auto isInside = [&](float place, int first) {
            const float pixel = place * Columns * cell - first * cell;
            return pixel >= size * margin - Tolerance && pixel <= size * (cell - margin) + Tolerance;
        };
        count +=
            !std::all_of(side, side + 4, [&](const Vertex& v) { return isInside(v.u, column) && isInside(v.v, row); });
    }
    return count;
}

} // namespace

TEST_CASE("No side of a block shows what lies next to its picture") {
    constexpr int LastStemAge = 7;
    Scene scene;
    int drawn = 0;
    for (int id = 1; id < Tile::NUM_BLOCK_TYPES; ++id) {
        Tile* tile = Tile::tiles[id];
        if (!tile) continue;
        for (int data = 0; data < 16; ++data) {
            if (tile->getRenderShape() == Tile::SHAPE_STEM && data > LastStemAge) break;
            CAPTURE(id);
            CAPTURE(data);
            for (int kind = 0; kind < Scene::Kinds; ++kind) {
                CAPTURE(kind);
                scene.build(id, data, kind);
                const std::vector<Vertex> chunk = scene.drawInChunk(tile);
                REQUIRE(chunk.size() % 4 == 0);
                drawn += !chunk.empty();
                CHECK(countStrays(chunk, TileMargins::CellSize, TileMargins::Margin) == 0);
                CHECK(countStrays(scene.drawCracks(tile), TerrainAtlas::TileSize, 0) == 0);
            }
            CHECK(countStrays(drawInHand(tile, data), TerrainAtlas::TileSize, 0) == 0);
        }
    }
    CHECK(drawn > 5000);
}

TEST_CASE("The top of a bed shows all of its picture") {
    Scene scene;
    scene.build(Tile::bed->id, 0, 0);
    const std::vector<Vertex> vertices = scene.drawInChunk(Tile::bed);
    // All four corners are at its height, unlike those of the sides
    std::vector<Vertex> top;
    for (std::size_t i = 0; i < vertices.size(); i += 4)
        if (std::all_of(&vertices[i], &vertices[i] + 4, [](const Vertex& v) { return v.y == Y + 9 / 16.0f; }))
            top.insert(top.end(), &vertices[i], &vertices[i] + 4);
    REQUIRE_FALSE(top.empty());
    const auto [left, right] = std::ranges::minmax(top, {}, &Vertex::u);
    const float width = TerrainAtlas::TileSize / static_cast<float>(TerrainAtlas::Columns * TileMargins::CellSize);
    CHECK(right.u - left.u == doctest::Approx(width));
}
