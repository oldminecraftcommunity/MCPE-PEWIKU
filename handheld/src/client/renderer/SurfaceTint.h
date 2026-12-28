#ifndef NET_MINECRAFT_CLIENT_RENDERER__SurfaceTint_H__
#define NET_MINECRAFT_CLIENT_RENDERER__SurfaceTint_H__

#include "surface/CornerCache.h"

class Tile;

// The colour of water, snow and of the blocks of the land changes smoothly from place to place, so that large
// surfaces are less even. The places are the same in every world.
class SurfaceTint
{
public:
    // Null: the tile has the same colour everywhere. Grass shows the dirt in it on all faces but the upper one
    static SurfaceTint* get(const Tile* tile, int face);

    // Large areas with smaller ones on them, about from -1 to 1. width: of an area, in blocks; layer: other areas
    static float getNoise(float x, float y, float z, float width, float layer);

    // Scales the colour by the tint at a corner of a block
    void apply(int x, int y, int z, float* rgb);

private:
    struct Rgb {
        float r, g, b;
    };
    struct Areas {
        float width;
        // How much faster they change along y
        float steepness;
        float layer;
        // How much of the noise shows
        float contrast;
    };

    SurfaceTint(const Areas& areas, const Rgb& low, const Rgb& high) : areas(areas), low(low), high(high) {}

    static SurfaceTint Water, Snow, Grass, Dirt, Sand, Rock, Gravel, Leaves, Trunk;

    const Areas areas;
    const Rgb low, high;
    CornerCache<float> shares;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__SurfaceTint_H__*/
