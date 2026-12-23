#include "SurfaceTint.h"

#include "../../util/Mth.h"
#include "../../util/Random.h"
#include "../../world/level/levelgen/synth/SimplexNoise.h"
#include "../../world/level/material/Material.h"
#include "../../world/level/tile/Tile.h"

SurfaceTint SurfaceTint::Water(40, 0.45f, 0.35f, 0.15f);
SurfaceTint SurfaceTint::Snow(6, 0.10f, 0.08f, 0.04f);

SurfaceTint::SurfaceTint(float width, float redLoss, float greenLoss, float blueLoss)
    : width(width), loss{redLoss, greenLoss, blueLoss} {}

SurfaceTint* SurfaceTint::get(const Tile* tile) {
    if (tile->material == Material::water) return &Water;
    if (tile == Tile::snow || tile == Tile::topSnow) return &Snow;
    return nullptr;
}

float SurfaceTint::getDarkness(float x, float z) const {
    static const SimplexNoise noise = [] {
        Random random(1);
        return SimplexNoise(random);
    }();

    // Large areas with smaller ones on them
    const float value =
        noise.getValue(x / width, 0, z / width) + 0.5f * noise.getValue(x / width * 2.7f, 8, z / width * 2.7f);
    return Mth::clamp(0.4f + 0.6f * value, 0.0f, 1.0f);
}

void SurfaceTint::apply(float x, float z, float* rgb) {
    Known& place = known[Mth::floor(x) & (KnownSize - 1)][Mth::floor(z) & (KnownSize - 1)];
    if (place.x != x || place.z != z) {
        place.x = x;
        place.z = z;
        place.darkness = getDarkness(x, z);
    }
    for (int i = 0; i < 3; ++i)
        rgb[i] *= 1 - loss[i] * place.darkness;
}
