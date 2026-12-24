#include "CloudPattern.h"

#include "../../../util/Mth.h"
#include "../../../util/Random.h"

// In blocks
constexpr float RegionWidth = 900, ShapeWidth = 150, EdgeWidth = 52, DensityWidth = 240;
// The higher, the fewer clouds
constexpr float Threshold = 0.22f;

CloudPattern::CloudPattern(int seed) : CloudPattern(Random(seed)) {}

CloudPattern::CloudPattern(Random&& random) : regions(random), shapes(random), edges(random), density(random) {}

static float getNoise(const SimplexNoise& noise, float x, float z, float width, float layer = 0) {
    return noise.getValue(x / width, layer, z / width);
}

bool CloudPattern::hasCloud(float x, float z) const {
    // Clear and cloudy parts of the sky, clouds in them, bays in the clouds
    return 0.35f * getNoise(regions, x, z, RegionWidth) + getNoise(shapes, x, z, ShapeWidth) +
               0.45f * getNoise(edges, x, z, EdgeWidth) >
           Threshold;
}

float CloudPattern::getDensity(float x, float z) const {
    // Large areas with smaller ones on them
    const float value = getNoise(density, x, z, DensityWidth) + 0.2f * getNoise(density, x, z, DensityWidth / 2, 8);
    return Mth::clamp(0.55f + 0.75f * value, 0.0f, 1.0f);
}
