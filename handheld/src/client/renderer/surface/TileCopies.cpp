#include "TileCopies.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>

namespace {

using TileCopies::Pixels;

constexpr int Channels = 4;
constexpr unsigned char Half = 128;

int countSolid(const Pixels& pixels) {
    int count = 0;
    for (std::size_t i = 3; i < pixels.size(); i += Channels)
        count += pixels[i] >= Half;
    return count;
}

// A copy can be solid where the tile is empty
void paintHoles(Pixels& pixels, int solidCount) {
    int sums[3] = {};
    for (std::size_t i = 0; i < pixels.size(); i += Channels)
        for (int k = 0; k < 3 && pixels[i + 3] >= Half; ++k)
            sums[k] += pixels[i + k];
    for (std::size_t i = 0; i < pixels.size(); i += Channels)
        for (int k = 0; k < 3 && pixels[i + 3] < Half; ++k)
            pixels[i + k] = static_cast<unsigned char>(sums[k] / solidCount);
}

// Light adds up in the power of 2.2 of the numbers in a picture
Pixels halve(const Pixels& pixels, int side) {
    constexpr float Gamma = 2.2f;
    static const std::array<float, 256> lights = [] {
        std::array<float, 256> result;
        for (int i = 0; i < 256; ++i)
            result[i] = std::pow(i / 255.0f, Gamma);
        return result;
    }();

    const int half = side / 2;
    Pixels result(half * half * Channels);
    for (int y = 0; y < half; ++y)
        for (int x = 0; x < half; ++x) {
            float light[3] = {}, solid = 0;
            for (int i = 0; i < 4; ++i) {
                const unsigned char* pixel = &pixels[((y * 2 + (i >> 1)) * side + x * 2 + (i & 1)) * Channels];
                const float weight = pixel[3] + 0.01f;
                for (int k = 0; k < 3; ++k)
                    light[k] += weight * lights[pixel[k]];
                solid += weight;
            }
            unsigned char* pixel = &result[(y * half + x) * Channels];
            for (int k = 0; k < 3; ++k)
                pixel[k] = static_cast<unsigned char>(std::pow(light[k] / solid, 1 / Gamma) * 255 + 0.5f);
            pixel[3] = static_cast<unsigned char>(solid / 4);
        }
    return result;
}

void cutOut(Pixels& pixels, float solidShare) {
    std::vector<unsigned char> order;
    for (std::size_t i = 3; i < pixels.size(); i += Channels)
        order.push_back(pixels[i]);
    std::ranges::sort(order, std::greater());
    const int solidCount = (std::max)(static_cast<int>(std::lround(solidShare * order.size())), 1);
    const unsigned char least = (std::max)(order[solidCount - 1], static_cast<unsigned char>(1));
    for (std::size_t i = 3; i < pixels.size(); i += Channels)
        pixels[i] = pixels[i] >= least ? 255 : 0;
}

} // namespace

std::vector<Pixels> TileCopies::make(const unsigned char* source, int side, bool isBlended) {
    const int count = side * side;
    Pixels pixels(source, source + count * Channels);
    const int solidCount = countSolid(pixels);
    const bool isCutOut = !isBlended && solidCount > 0 && solidCount < count;
    if (isCutOut) paintHoles(pixels, solidCount);

    std::vector<Pixels> copies;
    for (; side > 1; side /= 2) {
        pixels = halve(pixels, side);
        copies.push_back(pixels);
        if (isCutOut) cutOut(copies.back(), solidCount / static_cast<float>(count));
    }
    return copies;
}
