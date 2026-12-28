#include "CloudShadeMap.h"

#include <algorithm>
#include <cmath>

#include "CloudPattern.h"
#include "CloudRenderer.h"
#include "../../../util/Mth.h"

namespace {

constexpr int Size = CloudShadeMap::Size;

// Each pixel becomes the mean of itself and of its neighbours. step: 1 along a row, Size along a column
void blur(std::vector<float>& shades, int step) {
    const std::vector<float> sharp = shades;
    for (int row = 0; row < Size; ++row)
        for (int column = 0; column < Size; ++column) {
            const int place = step == 1 ? column : row, i = row * Size + column;
            const float before = sharp[place > 0 ? i - step : i], after = sharp[place < Size - 1 ? i + step : i];
            shades[i] = (before + sharp[i] + after) / 3;
        }
}

} // namespace

CloudShadeMap::CloudShadeMap(const CloudPattern& pattern, long long x, long long z) : pixels(Size * Size) {
    constexpr int CellSize = CloudRenderer::CellSize, CellPixels = CellSize / BlocksPerPixel;
    constexpr float Middle = CellSize / 2.0f;
    // A thin cloud also gives some shade
    constexpr float Thinnest = 0.25f;

    std::vector<float> shades(Size * Size);
    for (int row = 0; row < Size; row += CellPixels)
        for (int column = 0; column < Size; column += CellPixels) {
            const auto cellX = static_cast<float>(x + column * BlocksPerPixel);
            const auto cellZ = static_cast<float>(z + row * BlocksPerPixel);
            if (!pattern.hasCloud(cellX + Middle, cellZ + Middle)) continue;
            for (int i = 0; i < CellPixels; ++i)
                for (int j = 0; j < CellPixels; ++j) {
                    const float density =
                        pattern.getDensity(cellX + (j + 0.5f) * BlocksPerPixel, cellZ + (i + 0.5f) * BlocksPerPixel);
                    shades[(row + i) * Size + column + j] = Mth::lerp(Thinnest, 1.0f, density);
                }
        }
    for (int step : {1, Size, 1, Size})
        blur(shades, step);
    std::ranges::transform(shades, pixels.begin(), [](float shade) {
        return static_cast<unsigned char>(shade * 255 + 0.5f);
    });
}

float CloudShadeMap::get(float x, float z) const {
    const float column = x / BlocksPerPixel - 0.5f, row = z / BlocksPerPixel - 0.5f;
    const int left = Mth::floor(column), top = Mth::floor(row);
    const auto at = [this](int column, int row) {
        return pixels[Mth::clamp(row, 0, Size - 1) * Size + Mth::clamp(column, 0, Size - 1)] / 255.0f;
    };
    const float right = column - left, down = row - top;
    return Mth::lerp(
        Mth::lerp(at(left, top), at(left + 1, top), right), Mth::lerp(at(left, top + 1), at(left + 1, top + 1), right),
        down
    );
}
