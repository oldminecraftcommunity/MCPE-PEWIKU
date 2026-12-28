#include "SidePainter.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "../../../util/Mth.h"
#include "../../../world/Facing.h"
#include "../../../world/level/LevelSource.h"
#include "../../../world/level/tile/LeafTile.h"
#include "../../../world/level/tile/Tile.h"

namespace {

// How dark the sides and the corners of a tile get: the light that is left, in this power
struct Softness {
    float power = 0.8f;
    // Of the light that a side has by its direction, if it differs
    float facePower = 0;
    std::array<float, 6> faceLights;
};

const Softness& getSoftness(const Tile* tile) {
    static const std::array<Softness, Tile::NUM_BLOCK_TYPES> table = [] {
        std::array<Softness, Tile::NUM_BLOCK_TYPES> result;
        result[Tile::leaves->id].power = 0.65f;
        result[Tile::sand->id].power = 0.55f;
        result[Tile::sandStone->id].power = 0.7f;
        result[Tile::snow->id].power = result[Tile::topSnow->id].power = 0.45f;
        result[Tile::water->id].facePower = result[Tile::calmWater->id].facePower = 0.27f;

        // The bottom, the top, north and south, west and east
        constexpr float FaceLights[6] = {0.5f, 1, 0.8f, 0.8f, 0.6f, 0.6f};
        for (Softness& softness : result)
            for (int face = 0; face < 6; ++face)
                softness.faceLights[face] =
                    std::pow(FaceLights[face], softness.facePower != 0 ? softness.facePower : softness.power);
        return result;
    }();
    return table[tile->id];
}

} // namespace

SidePainter::SidePainter(LevelSource* level, ColdMap* coldMap)
    : level(level), surfacePainter(level, coldMap), cell(), face(0), surface(nullptr), colors() {}

float SidePainter::getFaceLight(const Tile* tile, int face) {
    return getSoftness(tile).faceLights[face];
}

SkyPart SidePainter::getSkyPart(int face) {
    switch (face) {
    case Facing::NORTH:
    case Facing::SOUTH: return SkyPart::NorthSouth;
    case Facing::WEST: return SkyPart::West;
    case Facing::EAST: return SkyPart::East;
    default: return SkyPart::Whole;
    }
}

void SidePainter::setSide(Tile* tile, int x, int y, int z, int face, float depth, bool isSmooth) {
    cell[0] = x;
    cell[1] = y;
    cell[2] = z;
    this->face = face;
    if (isSmooth) {
        light.calculate(level, tile, x, y, z, face, depth);
        return;
    }
    const bool isInside = depth < 1;
    light.setEven(
        isInside ? tile->getLight(level, x, y, z)
                 : tile->getLight(level, x + Facing::STEP_X[face], y + Facing::STEP_Y[face], z + Facing::STEP_Z[face])
    );
}

void SidePainter::setSurface(const Tile* tile, int tileFace, int color) {
    surface = tile;
    const int data = tile == Tile::leaves ? level->getData(cell[0], cell[1], cell[2]) : 0;
    const float faceLight = getFaceLight(tile, face);

    const int* axes = SideLight::Axes[face];
    int corner[3];
    corner[axes[0]] = cell[axes[0]] + (face & 1); // Odd faces look along their axis, even ones against it
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 2; ++j) {
            corner[axes[1]] = cell[axes[1]] + i;
            corner[axes[2]] = cell[axes[2]] + j;
            float* rgba = colors[i][j];
            for (int k = 0; k < 3; ++k)
                rgba[k] = (color >> (16 - 8 * k) & 0xff) / 255.0f;
            rgba[3] = 1;
            surfacePainter.paint(tile, tileFace, data, corner[0], corner[1], corner[2], rgba);
            for (int k = 0; k < 3; ++k)
                rgba[k] *= faceLight;
        }
}

void SidePainter::paintGrass(int x, int y, int z, float* color) {
    surfacePainter.paint(Tile::grass, Facing::UP, 0, x, y, z, color);
}

SideVertex SidePainter::getCorner(float x, float y, float z, float u, float v, float alpha) const {
    const SideLight::Point point = light.at(x, y, z);
    SideVertex vertex = {x, y, z, u, v, {}, point.light, getSkyPart(face)};

    const float place[3] = {x - cell[0], y - cell[1], z - cell[2]};
    const float i = Mth::clamp(place[SideLight::Axes[face][1]], 0.0f, 1.0f);
    const float j = Mth::clamp(place[SideLight::Axes[face][2]], 0.0f, 1.0f);
    for (int k = 0; k < 4; ++k)
        vertex.color[k] = Mth::lerp(
            Mth::lerp(colors[0][0][k], colors[0][1][k], j), Mth::lerp(colors[1][0][k], colors[1][1][k], j), i
        );
    vertex.color[3] *= alpha;
    if (point.shade == 1) return vertex;

    const float shade = std::pow(point.shade, getSoftness(surface).power);
    // On snow the shade is blue
    const bool isSnow = surface == Tile::snow || surface == Tile::topSnow;
    const float shades[3] = {shade, isSnow ? std::pow(shade, 0.75f) : shade, isSnow ? std::pow(shade, 0.4f) : shade};
    for (int k = 0; k < 3; ++k)
        vertex.color[k] *= shades[k];
    return vertex;
}
