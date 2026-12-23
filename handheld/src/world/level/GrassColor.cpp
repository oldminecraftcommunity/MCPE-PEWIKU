#include "GrassColor.h"

#include <cmath>
#include <vector>

#include "../../util/Mth.h"
#include "../../util/Random.h"
#include "levelgen/synth/SimplexNoise.h"

static float getNoise(int x, int z) {
    static const std::vector<SimplexNoise> octaves = [] {
        Random random(89328); // MCPE 0.11
        std::vector<SimplexNoise> result;
        for (int i = 0; i < 5; ++i)
            result.push_back(SimplexNoise(random));
        return result;
    }();

    // Every octave is twice as wide and twice as strong as the one before
    float value = 0, width = 1;
    for (const SimplexNoise& octave : octaves) {
        value += octave.getValue(x / width, 0, z / width) * width;
        width *= 2;
    }
    return value;
}

// From -4 to 3
static int getGrain(int x, int z) {
    unsigned int hash = (unsigned int)x * 3129871u ^ (unsigned int)z * 116129781u;
    hash = hash * hash * 42317861u + hash * 11u;
    return (int)(hash >> 16 & 7) - 4;
}

int GrassColor::vary(int color, int x, int z) {
    const int difference = (int)(std::floor(getNoise(x, z)) * 0.5f) + getGrain(x, z);
    int result = 0;
    for (int shift = 0; shift <= 16; shift += 8)
        result |= Mth::clamp((color >> shift & 0xff) + difference, 0, 0xff) << shift;
    return result;
}
