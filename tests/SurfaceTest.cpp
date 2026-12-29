#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <vector>

#include "SharedConstants.h"
#include "client/renderer/SurfaceTint.h"
#include "client/renderer/TextureData.h"
#include "client/renderer/surface/ColdMap.h"
#include "client/renderer/surface/TerrainAtlas.h"
#include "client/renderer/surface/TileCopies.h"
#include "client/renderer/surface/TileSprite.h"
#include "server/ServerLevel.h"
#include "world/Facing.h"
#include "world/level/LevelSettings.h"
#include "world/level/biome/BiomeSource.h"
#include "world/level/material/Material.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/tile/LeafTile.h"
#include "world/level/tile/Tile.h"

namespace {

constexpr int Size = 256;

} // namespace

TEST_CASE("Surfaces change their colour smoothly, and differ over a large area") {
    for (Tile* tile :
         {Tile::grass, Tile::dirt, Tile::sand, Tile::rock, Tile::gravel, Tile::treeTrunk, (Tile*)Tile::leaves,
          Tile::water, Tile::calmWater, Tile::snow, Tile::topSnow}) {
        CAPTURE(tile->id);
        SurfaceTint* tint = SurfaceTint::get(tile, Facing::UP);
        REQUIRE(tint != nullptr);
        float darkest = 9, lightest = 0, largestStep = 0;
        double sum = 0;
        for (int x = 0; x < Size; ++x) {
            float previous = -1;
            for (int z = 0; z < Size; ++z) {
                float rgb[3] = {1, 1, 1};
                tint->apply(x, 64, z, rgb);
                const float light = (rgb[0] + rgb[1] + rgb[2]) / 3;
                sum += light;
                darkest = (std::min)(darkest, light);
                lightest = (std::max)(lightest, light);
                if (previous >= 0) largestStep = (std::max)(largestStep, std::fabs(light - previous));
                previous = light;
            }
        }
        CHECK(lightest - darkest > 0.04f);
        // The areas of leaves and trunks are not much larger than a block
        CHECK(largestStep < (tile == Tile::leaves || tile == Tile::treeTrunk ? 0.15f : 0.09f));
        CHECK(sum / (Size * Size) == doctest::Approx(1).epsilon(tile->material == Material::water ? 0.2 : 0.06));
    }
    CHECK(SurfaceTint::get(Tile::lava, Facing::UP) == nullptr);
    CHECK(SurfaceTint::get(Tile::wood, Facing::UP) == nullptr);
    // An ore has the colour of the rock around it, and the side of the grass that of dirt
    CHECK(SurfaceTint::get(Tile::coalOre, Facing::UP) == SurfaceTint::get(Tile::rock, Facing::UP));
    CHECK(SurfaceTint::get(Tile::grass, Facing::NORTH) == SurfaceTint::get(Tile::dirt, Facing::NORTH));
}

TEST_CASE("It is cold where snow lies") {
    MemoryLevelStorage storage;
    ServerLevel level(&storage, "cold-map", LevelSettings(314, GameType::Creative), SharedConstants::GeneratorVersion);
    ColdMap map(&level);
    int coldest = 0;
    for (int x = 0; x < Size; x += 7)
        for (int z = 0; z < Size; z += 7) {
            const float temperature = level.getBiomeSource()->getTemperatureBlock(x, z, 1, 1)[0];
            const float cold = map.get(x, 64, z, 0.05f);
            CHECK((cold > 0.5f) == (temperature < 0.5f));
            CHECK(map.get(x, 100, z, 0.05f) >= cold);
            CHECK(map.get(x, 64, z, 0.05f, 0.02f) >= cold);
            coldest += cold == 1;
        }
    CHECK(coldest > 0);
    CHECK(map.get(-20, 64, 300, 0.05f) == map.get(0, 64, 271, 0.05f));
}

TEST_CASE("The world gets its grey pictures and fringes from the others") {
    TextureData image;
    image.w = image.h = 256;
    std::vector<unsigned char> pixels(256 * 256 * 4);
    image.data = pixels.data();
    const auto at = [&](int tile, int x, int y) {
        return &pixels[((tile / 16 * 16 + y) * 256 + tile % 16 * 16 + x) * 4];
    };
    const auto fill = [&](int tile, int rows, std::array<unsigned char, 4> color) {
        for (int y = 0; y < rows; ++y)
            for (int x = 0; x < 16; ++x)
                std::ranges::copy(color, at(tile, x, y));
    };
    const std::array<unsigned char, 4> dirt = {120, 80, 50, 255}, green = {90, 160, 60, 255},
                                       white = {250, 250, 255, 255};
    for (int tile : {2, TerrainAtlas::GrassSide, TerrainAtlas::SnowyGrassSide})
        fill(tile, 16, dirt);
    fill(TerrainAtlas::GrassSide, 4, green);
    fill(TerrainAtlas::SnowyGrassSide, 4, white);
    fill(TerrainAtlas::GrassFringe, 4, {150, 150, 150, 255});
    fill(52, 16, {20, 100, 10, 255});

    TerrainAtlas::prepare(image);
    for (int y : {0, 3, 4, 15}) {
        CHECK(std::ranges::equal(std::span(at(TerrainAtlas::BareGrassSide, 5, y), 4), dirt));
        CHECK(at(TerrainAtlas::SnowFringe, 5, y)[3] == (y < 4 ? 255 : 0));
    }
    CHECK(std::ranges::equal(std::span(at(TerrainAtlas::SnowFringe, 5, 0), 4), white));
    CHECK(at(52, 3, 3)[0] == at(52, 3, 3)[1]);
    CHECK(at(52, 3, 3)[1] == at(52, 3, 3)[2]);
    for (int i = 0; i < 16; ++i)
        CHECK(std::ranges::equal(std::span(at(TerrainAtlas::PlainIce, i, i), 4), std::span(at(67, 1, 1), 4)));
    // The block in the hand keeps its side
    CHECK(std::ranges::equal(std::span(at(TerrainAtlas::GrassSide, 5, 0), 4), green));
}

TEST_CASE("Small copies of a tile keep its colour and its holes") {
    constexpr int Side = 16;
    // Red with holes of green in a third of the pixels
    std::vector<unsigned char> sieve;
    for (int i = 0; i < Side * Side; ++i) {
        const bool isHole = (i % Side + i / Side) % 3 == 0;
        for (int value : {isHole ? 0 : 200, isHole ? 255 : 0, 0, isHole ? 0 : 255})
            sieve.push_back(static_cast<unsigned char>(value));
    }

    int side = Side;
    for (const TileCopies::Pixels& copy : TileCopies::make(sieve.data(), Side, false)) {
        side /= 2;
        REQUIRE(copy.size() == static_cast<std::size_t>(side) * side * 4);
        int solid = 0;
        for (std::size_t i = 0; i < copy.size(); i += 4) {
            CHECK(std::abs(copy[i] - 200) <= 2);
            CHECK(copy[i + 1] <= 2);
            CHECK((copy[i + 3] == 0 || copy[i + 3] == 255));
            solid += copy[i + 3] == 255;
        }
        CHECK(solid >= std::lround(side * side * 0.66f));
    }
    CHECK(side == 1);
    // Paint gets thinner in place of holes
    CHECK(TileCopies::make(sieve.data(), Side, true).back()[3] == doctest::Approx(170).epsilon(0.02));
}

TEST_CASE("Every tile of the chunks' texture has a place of its own, with margins") {
    using Texture = TileSprite::Texture;
    const TileSprite first(0, Texture::Chunks), next(1, Texture::Chunks);
    CHECK(first.getU(0) * 512 == 8);
    CHECK(first.getU(16) * 512 == 24);
    CHECK(next.getU(0) * 512 == 40);
    CHECK(TileSprite(16, Texture::Chunks).getV(0) * 512 == 40);
    // The picture of what flows goes on over four tiles
    const TileSprite flowing(12 * 16 + 14, Texture::Chunks);
    CHECK(flowing.getU(0) * 512 == 14 * 32 + 16);
    CHECK(flowing.getV(32) * 512 == 14 * 32 - 16);
    CHECK(TileSprite(13 * 16 + 15, Texture::Chunks).getU(0) == flowing.getU(16));

    // In the file the pictures touch, and the last pixel ends just before the next one
    const TileSprite inFile(0, Texture::File);
    CHECK(inFile.getU(8) * 256 == 8);
    CHECK(inFile.getU(16) < TileSprite(1, Texture::File).getU(0));
    CHECK(inFile.getU(16) * 256 == doctest::Approx(16).epsilon(0.001));
}

TEST_CASE("Only some sides of some blocks turn their texture, all four ways as often") {
    int counts[4] = {};
    for (int x = 0; x < 64; ++x)
        for (int y = 0; y < 8; ++y)
            for (int z = 0; z < 64; ++z) {
                const int turn = Tile::dirt->getTextureTurn(Facing::NORTH, x, y, z);
                REQUIRE(turn >= 0);
                REQUIRE(turn < 4);
                ++counts[turn];
                CHECK_FALSE(Tile::grass->getTextureTurn(Facing::NORTH, x, y, z) != 0);
                CHECK_FALSE(Tile::rock->getTextureTurn(Facing::UP, x, y, z) != 0);
            }
    for (int count : counts) {
        CHECK(count > 64 * 64 * 8 / 4 * 0.9f);
        CHECK(count < 64 * 64 * 8 / 4 * 1.1f);
    }
    // Icons are drawn at zero
    CHECK(Tile::dirt->getTextureTurn(Facing::NORTH, 0, 0, 0) == 0);
    // The numbers of 0.11
    CHECK(Tile::grass->getTextureTurn(Facing::UP, 1, 64, 1) == 3);
}
