#include "ColdMap.h"

#include <algorithm>

#include "../../../util/Mth.h"
#include "../../../world/level/Level.h"
#include "../../../world/level/biome/BiomeSource.h"

ColdMap::ColdMap(Level* level) : level(level), temperatures(Size * Size) {}

float ColdMap::get(int x, int y, int z, float border, float shift) {
    // As RandomLevelSource::postProcess lays the snow
    const float temperature = getTemperature(x, z) - (y - 64) / 64.0f * 0.3f - shift;
    return Mth::smoothStep((0.5f + border - temperature) / (2 * border));
}

float ColdMap::getTemperature(int x, int z) {
    x = Mth::clamp(x, 0, Size - 1);
    z = Mth::clamp(z, 0, Size - 1);
    const int squareX = x / SquareSize, squareZ = z / SquareSize;
    bool& isSquareKnown = isKnown[squareX * Squares + squareZ];
    if (!isSquareKnown) {
        isSquareKnown = true;
        const int x0 = squareX * SquareSize, z0 = squareZ * SquareSize;
        const float* square = level->getBiomeSource()->getTemperatureBlock(x0, z0, SquareSize, SquareSize);
        for (int i = 0; i < SquareSize; ++i)
            std::copy_n(square + i * SquareSize, SquareSize, &temperatures[(x0 + i) * Size + z0]);
    }
    return temperatures[x * Size + z];
}
