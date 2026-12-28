#include "SidePicture.h"

#include <algorithm>
#include <cmath>

#include "TerrainAtlas.h"

using TerrainAtlas::Columns;
using TerrainAtlas::TileSize;

// To where the next picture begins
constexpr float LastPixel = TileSize - 0.01f;

SidePicture::SidePicture(const SideCorner* corners) {
    std::copy_n(corners, 4, this->corners);
    float left = 1, top = 1;
    for (const SideCorner& corner : this->corners) {
        left = (std::min)(left, corner.u);
        top = (std::min)(top, corner.v);
    }
    constexpr float Tolerance = 0.001f;
    const int column = static_cast<int>(left * Columns + Tolerance), row = static_cast<int>(top * Columns + Tolerance);
    tile = row * Columns + column;

    shown = {TileSize, TileSize, 0, 0};
    for (int i = 0; i < 4; ++i) {
        const auto toPixel = [](float place, int first) {
            return static_cast<int>(std::lround((place * Columns - first) * TileSize));
        };
        pixels[i] = {toPixel(corners[i].u, column), toPixel(corners[i].v, row)};
        shown.left = (std::min)(shown.left, pixels[i].u);
        shown.top = (std::min)(shown.top, pixels[i].v);
        shown.right = (std::max)(shown.right, pixels[i].u);
        shown.bottom = (std::max)(shown.bottom, pixels[i].v);
    }
    const bool isTurned = pixels[1].u == pixels[0].u;
    alongRow = isTurned ? 3 : 1;
    alongColumn = isTurned ? 1 : 3;
}

Vec3 SidePicture::getPlace(float u, float v) const {
    const SideCorner &from = corners[0], &right = corners[alongRow], &down = corners[alongColumn];
    const float i = (u - pixels[0].u) / (pixels[alongRow].u - pixels[0].u);
    const float j = (v - pixels[0].v) / (pixels[alongColumn].v - pixels[0].v);
    return Vec3(
        from.x + (right.x - from.x) * i + (down.x - from.x) * j,
        from.y + (right.y - from.y) * i + (down.y - from.y) * j, from.z + (right.z - from.z) * i + (down.z - from.z) * j
    );
}

bool SidePicture::cut(const Pixels& part, SideCorner* result) const {
    const int left = (std::max)(part.left, shown.left), right = (std::min)(part.right, shown.right);
    const int top = (std::max)(part.top, shown.top), bottom = (std::min)(part.bottom, shown.bottom);
    if (left >= right || top >= bottom) return false;

    for (int i = 0; i < 4; ++i) {
        const float u = static_cast<float>(pixels[i].u == shown.left ? left : right);
        const float v = static_cast<float>(pixels[i].v == shown.top ? top : bottom);
        const Vec3 place = getPlace(u, v);
        result[i] = {
            place.x, place.y, place.z, (tile % Columns + (std::min)(u, LastPixel) / TileSize) / Columns,
            (tile / Columns + (std::min)(v, LastPixel) / TileSize) / Columns
        };
    }
    return true;
}
