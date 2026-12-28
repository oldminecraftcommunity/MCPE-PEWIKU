#include "SurfacePainter.h"

#include <algorithm>
#include <cmath>

#include "ColdMap.h"
#include "../SurfaceTint.h"
#include "../../../util/Mth.h"
#include "../../../world/Facing.h"
#include "../../../world/level/LevelSource.h"
#include "../../../world/level/material/Material.h"
#include "../../../world/level/tile/LeafTile.h"
#include "../../../world/level/tile/Tile.h"

namespace {

void mix(float* color, const float (&other)[3], float share) {
    for (int i = 0; i < 3; ++i)
        color[i] = Mth::lerp(color[i], other[i], share);
}

} // namespace

void SurfacePainter::paint(const Tile* tile, int face, int data, int x, int y, int z, float* color) {
    if (tile->material == Material::water) {
        paintWater(face, x, y, z, color);
        return;
    }
    if (tile == Tile::ice) {
        paintIce(x, y, z, color);
        return;
    }
    if (SurfaceTint* tint = SurfaceTint::get(tile, face)) tint->apply(x, y, z, color);
    if (tile == Tile::leaves) paintLeaves(data & LeafTile::LEAF_TYPE_MASK, x, y, z, color);

    if (coldMap && tile == Tile::grass && face == Facing::UP) {
        constexpr float Cool[3] = {0.86f, 0.95f, 1.45f};
        const float cold = coldMap->get(x, y, z, 0.09f, 0.03f);
        for (int i = 0; i < 3; ++i)
            color[i] *= Mth::lerp(1.0f, Cool[i], cold);
    }
}

void SurfacePainter::paintLeaves(int kind, int x, int y, int z, float* color) {
    const float over = countLeavesOver(x, y, z) / 4.0f;

    const float cold = coldMap ? coldMap->get(x, y, z, 0.05f, 0.02f) : 0;
    if (cold > 0) {
        constexpr float Snow[3] = {0.95f, 0.98f, 1.00f};
        const float openness = (std::max)(1 - over / 1.5f, 0.0f);
        if (kind == LeafTile::EVERGREEN_LEAF) {
            // Snow lies in spots on what the branches above leave open
            const float noise = SurfaceTint::getNoise((float)x, (float)y, (float)z, 7, 5);
            const float spots = Mth::smoothStep(0.65f + 0.6f * noise);
            mix(color, Snow, cold * openness * openness * (0.45f + 0.55f * spots));
        } else {
            mix(color, Snow, cold * (0.72f + 0.28f * openness));
        }
    }

    const float light = 1.11f - 0.09f * over;
    for (int i = 0; i < 3; ++i)
        color[i] *= light;
}

void SurfacePainter::paintIce(int x, int y, int z, float* color) {
    constexpr float Thin[3] = {0.66f, 0.88f, 1.00f};
    const float noise = SurfaceTint::getNoise((float)x, (float)y, (float)z, 13, 21);
    const float thickness = Mth::smoothStep(0.5f + 0.6f * noise);
    for (int i = 0; i < 3; ++i)
        color[i] *= Mth::lerp(Thin[i], 1.0f, thickness);
    color[3] = 0.45f + 0.5f * thickness;
}

void SurfacePainter::paintWater(int face, int x, int y, int z, float* color) {
    constexpr float Shallow[3] = {0.56f, 0.86f, 0.98f}, Deep[3] = {0.20f, 0.46f, 0.82f};
    constexpr float ColdShallow[3] = {0.60f, 0.86f, 0.97f}, ColdDeep[3] = {0.20f, 0.44f, 0.74f};
    const float depth = Mth::smoothStep(getWaterDepth(x, y - 1, z) * 1.15f);
    const float cold = coldMap ? coldMap->get(x, y, z, 0.07f, 0.02f) : 0;
    float tint[3] = {1, 1, 1};
    SurfaceTint::get(Tile::water, face)->apply(x, y, z, tint);
    for (int i = 0; i < 3; ++i)
        color[i] *=
            Mth::lerp(Mth::lerp(Shallow[i], ColdShallow[i], cold), Mth::lerp(Deep[i], ColdDeep[i], cold), depth) *
            Mth::lerp(1.0f, tint[i], 0.35f);
    color[3] = 0.55f + 0.33f * depth;

    if (face != Facing::UP) return;
    // The edge of the water is light
    bool isShore = false;
    for (int i = 0; i < 4; ++i)
        isShore = isShore || !isWater(x - (i & 1), y - 1, z - (i >> 1));
    if (!isShore) return;
    constexpr float Foam[3] = {0.88f, 0.98f, 1.00f};
    mix(color, Foam, 0.75f);
    color[3] = 0.62f;
}

bool SurfacePainter::isWater(int x, int y, int z) const {
    const int tile = level->getTile(x, y, z);
    return tile == Tile::water->id || tile == Tile::calmWater->id;
}

float SurfacePainter::getWaterDepth(int x, int y, int z) {
    constexpr int Radius = 3;
    return waterDepths.get(x, y, z, [&] {
        float sum = 0, weights = 0;
        for (int i = -Radius; i < Radius; ++i)
            for (int j = -Radius; j < Radius; ++j) {
                const float dx = i + 0.5f, dz = j + 0.5f;
                const float weight = 1.15f - std::sqrt(dx * dx + dz * dz) / Radius;
                if (weight <= 0) continue;
                weights += weight;
                sum += weight * columnDepths.get(x + i, y, z + j, [&] {
                    int depth = 0;
                    while (depth < MaxWaterDepth && isWater(x + i, y - depth, z + j))
                        ++depth;
                    return depth;
                });
            }
        return sum / weights / MaxWaterDepth;
    });
}

int SurfacePainter::countLeavesOver(int x, int y, int z) {
    return leavesOver.get(x, y, z, [&] {
        int count = 0;
        for (int up = 0; up < 3; ++up)
            for (int i = 0; i < 4; ++i)
                count += level->getTile(x - (i & 1), y + up, z - (i >> 1)) == Tile::leaves->id;
        return count;
    });
}
