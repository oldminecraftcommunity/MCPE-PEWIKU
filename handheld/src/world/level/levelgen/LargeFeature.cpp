#include "LargeFeature.h"
#include "../Level.h"

LargeFeature::LargeFeature() : radius(8) {}

LargeFeature::~LargeFeature() = default;

void LargeFeature::apply(
    ChunkSource* chunkSource, Level* level, int xOffs, int zOffs, unsigned char* blocks, int blocksSize
) {
    int r = radius;

    random.setSeed(level->getSeed());
    // Unsigned: the products wrap around, which is undefined for signed types.
    const unsigned int xScale = random.nextLong() / 2 * 2 + 1;
    const unsigned int zScale = random.nextLong() / 2 * 2 + 1;

    for (int x = xOffs - r; x <= xOffs + r; x++) {
        for (int z = zOffs - r; z <= zOffs + r; z++) {
            random.setSeed(static_cast<int>(x * xScale + z * zScale) ^ level->getSeed());
            addFeature(level, x, z, xOffs, zOffs, blocks, blocksSize);
        }
    }
}
