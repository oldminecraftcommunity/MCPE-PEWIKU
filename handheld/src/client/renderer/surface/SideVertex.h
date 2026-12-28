#pragma once

#include <array>
#include <span>

#include "../LightColors.h"
#include "../../../world/level/CellLight.h"

// A corner of a side as it is drawn
struct SideVertex {
    float x, y, z;
    float u, v;
    // Red, green, blue and alpha: with the shade, without the light
    float color[4];
    CellLight light;
    SkyPart sky;

    // Two triangles blend the values at the corners of a side as the bilinear blend does only if both diagonals add
    // up to the same. Such a side is one quad. Another one becomes two in halves: four triangles around the middle.
    static std::span<const SideVertex> split(const SideVertex* corners, std::array<SideVertex, 8>& halves);

    // Adds the corner to the open batch of the tesselator
    void put() const;
};
