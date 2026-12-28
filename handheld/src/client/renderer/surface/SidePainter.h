#pragma once

#include "SideVertex.h"
#include "SurfacePainter.h"
#include "../SideLight.h"

class ColdMap;
class LevelSource;
class Tile;

// The look of a side of a tile: the light on it, the shade of the blocks around and the colour of its surface. All
// are known at the corners of the cell and blended between them.
class SidePainter
{
public:
    // coldMap: see SurfacePainter
    SidePainter(LevelSource* level, ColdMap* coldMap);

    // How light a side is by its direction, from 0 to 1
    static float getFaceLight(const Tile* tile, int face);
    // The sky that a side sees
    static SkyPart getSkyPart(int face);

    // depth: where the side lies in its cell, 1 at the border that it faces; isSmooth: false gives all of the side the
    // light of the cell in front of it
    void setSide(Tile* tile, int x, int y, int z, int face, float depth, bool isSmooth);
    // For the next corners of the side: the surface of a face of a tile. color: of this tile
    void setSurface(const Tile* tile, int tileFace, int color);

    SideVertex getCorner(float x, float y, float z, float u, float v, float alpha = 1) const;

    // The colour of a plant, as that of the ground under it
    void paintGrass(int x, int y, int z, float* color);

private:
    LevelSource* level;
    SurfacePainter surfacePainter;

    int cell[3], face;
    SideLight light;

    const Tile* surface;
    // Red, green, blue and alpha, along the two axes of the side
    float colors[2][2][4];
};
