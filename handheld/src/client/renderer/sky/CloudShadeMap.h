#pragma once

#include <array>
#include <vector>

class CloudPattern;

// How much the clouds shade each place under them, with soft edges
class CloudShadeMap
{
public:
    static constexpr int Size = 256;
    static constexpr int BlocksPerPixel = 4;
    static constexpr int Width = Size * BlocksPerPixel;

    // x, z: the lowest corner of the square that it covers, over the pattern, at a corner of a cell of the clouds
    CloudShadeMap(const CloudPattern& pattern, long long x, long long z);

    // From 0 to 255
    const std::vector<unsigned char>& getPixels() const { return pixels; }
    // From 0 to 1, between the pixels. In blocks from the corner
    float get(float x, float z) const;

private:
    std::vector<unsigned char> pixels;
};
