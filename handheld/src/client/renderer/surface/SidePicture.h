#pragma once

#include "../../../world/phys/Vec3.h"

// A corner of a side with its place in a picture, in the pixels of the picture, see TileSprite
struct SideCorner {
    float x, y, z;
    float u, v;
};

// How the pixels of a picture lie on a side. The side can turn them, or show only a part.
class SidePicture
{
public:
    struct Pixels {
        int left, top, right, bottom;
    };

    SidePicture(int tile, const SideCorner* corners);

    // The number of the picture
    int getTile() const { return tile; }
    // Of a pixel, or of one that would lie next to the side
    Vec3 getPlace(float u, float v) const;
    // The part of the side with these pixels, its corners in the same order. False when the side does not show them
    bool cut(const Pixels& part, SideCorner* corners) const;

private:
    struct Pixel {
        int u, v;
    };

    int tile;
    SideCorner corners[4];
    Pixel pixels[4];
    // What the side shows
    Pixels shown;
    // The corners next to the first one: along a row of the picture and along a column
    int alongRow, alongColumn;
};
