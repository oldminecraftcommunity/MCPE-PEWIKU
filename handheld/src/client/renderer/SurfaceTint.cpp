#include "SurfaceTint.h"

#include <array>

#include "../../util/Mth.h"
#include "../../util/Random.h"
#include "../../world/Facing.h"
#include "../../world/level/levelgen/synth/SimplexNoise.h"
#include "../../world/level/tile/LeafTile.h"
#include "../../world/level/tile/Tile.h"

SurfaceTint SurfaceTint::Water({40, 0, 1, 0.6f}, {0.55f, 0.65f, 0.85f}, {1, 1, 1});
SurfaceTint SurfaceTint::Snow({34, 0, 9, 0.5f}, {0.90f, 0.955f, 1}, {1, 1, 1});
SurfaceTint SurfaceTint::Grass({44, 0.5f, 6, 0.55f}, {0.84f, 0.95f, 0.90f}, {1.16f, 1.05f, 1.00f});
SurfaceTint SurfaceTint::Dirt({22, 2, 9, 0.55f}, {0.82f, 0.82f, 0.86f}, {1.10f, 1.07f, 1.03f});
SurfaceTint SurfaceTint::Sand({26, 1, 36, 0.55f}, {0.95f, 0.93f, 0.90f}, {1.02f, 1.02f, 1.04f});
SurfaceTint SurfaceTint::Rock({24, 2, 3, 0.55f}, {0.82f, 0.86f, 0.94f}, {1.10f, 1.08f, 1.05f});
SurfaceTint SurfaceTint::Gravel({24, 2, 39, 0.55f}, {0.82f, 0.86f, 0.94f}, {1.10f, 1.08f, 1.05f});
SurfaceTint SurfaceTint::Leaves({11, 1, 54, 0.55f}, {0.78f, 0.90f, 1.05f}, {1.22f, 1.07f, 0.95f});
SurfaceTint SurfaceTint::Trunk({9, 0.5f, 51, 0.55f}, {0.86f, 0.86f, 0.88f}, {1.08f, 1.07f, 1.05f});

SurfaceTint* SurfaceTint::get(const Tile* tile, int face) {
    static const std::array<SurfaceTint*, Tile::NUM_BLOCK_TYPES> tints = [] {
        std::array<SurfaceTint*, Tile::NUM_BLOCK_TYPES> result{};
        for (const Tile* water : {Tile::water, Tile::calmWater})
            result[water->id] = &Water;
        for (const Tile* snow : {Tile::snow, Tile::topSnow})
            result[snow->id] = &Snow;
        for (const Tile* sand : {Tile::sand, Tile::sandStone})
            result[sand->id] = &Sand;
        for (const Tile* rock :
             {Tile::rock, Tile::coalOre, Tile::ironOre, Tile::goldOre, Tile::lapisOre, Tile::emeraldOre,
              Tile::redStoneOre, Tile::redStoneOre_lit})
            result[rock->id] = &Rock;
        result[Tile::grass->id] = &Grass;
        result[Tile::dirt->id] = &Dirt;
        result[Tile::gravel->id] = &Gravel;
        result[Tile::leaves->id] = &Leaves;
        result[Tile::treeTrunk->id] = &Trunk;
        return result;
    }();
    if (tile == Tile::grass && face != Facing::UP) return &Dirt;
    return tints[tile->id];
}

float SurfaceTint::getNoise(float x, float y, float z, float width, float layer) {
    static const SimplexNoise noise = [] {
        Random random(7);
        return SimplexNoise(random);
    }();
    const float scale = 1 / width, fine = 2.6f / width;
    return noise.getValue(x * scale, y * scale + layer, z * scale) +
           0.4f * noise.getValue(x * fine, y * fine + layer + 40, z * fine);
}

void SurfaceTint::apply(int x, int y, int z, float* rgb) {
    const float share = shares.get(x, areas.steepness == 0 ? 0 : y, z, [&] {
        const float noise = getNoise((float)x, y * areas.steepness, (float)z, areas.width, areas.layer);
        return Mth::smoothStep(0.5f + areas.contrast * noise);
    });
    rgb[0] *= Mth::lerp(low.r, high.r, share);
    rgb[1] *= Mth::lerp(low.g, high.g, share);
    rgb[2] *= Mth::lerp(low.b, high.b, share);
}
