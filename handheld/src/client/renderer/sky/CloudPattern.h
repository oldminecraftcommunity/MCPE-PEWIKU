#pragma once

#include "../../../world/level/levelgen/synth/SimplexNoise.h"

class Random;

// Where the clouds of a world are and how dense they are. A seed always gives the same clouds.
class CloudPattern
{
public:
    explicit CloudPattern(int seed);

    // In blocks
    bool hasCloud(float x, float z) const;
    // From 0 for a barely seen cloud to 1 for a white one. Changes smoothly, whatever the shape of the cloud
    float getDensity(float x, float z) const;

private:
    explicit CloudPattern(Random&& random);

    SimplexNoise regions, shapes, edges, density;
};
