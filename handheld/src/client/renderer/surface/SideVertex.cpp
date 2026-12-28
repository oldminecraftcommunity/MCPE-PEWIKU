#include "SideVertex.h"

#include <algorithm>
#include <cmath>

#include "../Tesselator.h"

namespace {

// The difference between the diagonals, summed over red, green and blue. Below it a channel is off by under 1.3 of
// 255 levels at most.
constexpr float MaxTwist = 0.02f;

// How much a light level more adds to red, green and blue together at this level, see LightTexture
float getBrightnessOfLevel(float level) {
    const float rest = 4 - level / 5;
    return 0.8f / (rest * rest);
}

float getTwist(const SideVertex* q) {
    float brightness[4];
    for (int i = 0; i < 4; ++i)
        brightness[i] = q[i].color[0] + q[i].color[1] + q[i].color[2];
    const CellLight light02 = q[0].light + q[2].light, light13 = q[1].light + q[3].light;
    const float brightest =
        (std::max)((std::max)(light02.block, light02.sky), (std::max)(light13.block, light13.sky)) / 2;
    return std::fabs(brightness[0] - brightness[1] + brightness[2] - brightness[3]) +
           std::fabs(q[0].color[3] - q[1].color[3] + q[2].color[3] - q[3].color[3]) +
           (std::fabs(light02.block - light13.block) + std::fabs(light02.sky - light13.sky)) *
               getBrightnessOfLevel((std::min)(brightest, 15.0f));
}

} // namespace

std::span<const SideVertex> SideVertex::split(const SideVertex* q, std::array<SideVertex, 8>& halves) {
    if (getTwist(q) <= MaxTwist) return {q, 4};

    SideVertex middle = {};
    middle.sky = q[0].sky;
    for (int i = 0; i < 4; ++i) {
        middle.x += q[i].x / 4;
        middle.y += q[i].y / 4;
        middle.z += q[i].z / 4;
        middle.u += q[i].u / 4;
        middle.v += q[i].v / 4;
        middle.light = middle.light + q[i].light * 0.25f;
        for (int k = 0; k < 4; ++k)
            middle.color[k] += q[i].color[k] / 4;
    }
    // The tesselator cuts a quad along its first and third vertex, so each half gives two of the triangles
    halves = {middle, q[0], q[1], q[2], middle, q[2], q[3], q[0]};
    return halves;
}

void SideVertex::put() const {
    Tesselator& t = Tesselator::instance;
    t.color(color[0], color[1], color[2], color[3]);
    t.light(light, sky);
    t.vertexUV(x, y, z, u, v);
}
