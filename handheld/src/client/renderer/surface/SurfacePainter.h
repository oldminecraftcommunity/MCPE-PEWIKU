#pragma once

#include "CornerCache.h"

class ColdMap;
class LevelSource;
class Tile;

// What the place of a tile does to the colour of its surface, besides the light: soft areas on the land, crowns of
// trees that are darker below, depth of water, and the cold
class SurfacePainter
{
public:
    // Deeper than this many blocks all water is the same
    static constexpr int MaxWaterDepth = 6;

    // coldMap: null where it is warm everywhere
    SurfacePainter(LevelSource* level, ColdMap* coldMap) : level(level), coldMap(coldMap) {}

    // At a corner of its block. face: the side of the tile whose surface it is; data: of the tile; color: that of the
    // whole tile, red, green, blue and alpha
    void paint(const Tile* tile, int face, int data, int x, int y, int z, float* color);

private:
    void paintLeaves(int kind, int x, int y, int z, float* color);
    // Of the twelve blocks over a corner, three on each of the four around it
    int countLeavesOver(int x, int y, int z);

    void paintIce(int x, int y, int z, float* color);
    void paintWater(int face, int x, int y, int z, float* color);
    bool isWater(int x, int y, int z) const;
    // Around a corner of the surface in this layer of blocks: from 0 at the shore to 1
    float getWaterDepth(int x, int y, int z);

    LevelSource* level;
    ColdMap* coldMap;
    CornerCache<int> leavesOver;
    // Of the columns of blocks, and the blend of them at the corners
    CornerCache<int> columnDepths;
    CornerCache<float> waterDepths;
};
