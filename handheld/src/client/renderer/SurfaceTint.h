#ifndef NET_MINECRAFT_CLIENT_RENDERER__SurfaceTint_H__
#define NET_MINECRAFT_CLIENT_RENDERER__SurfaceTint_H__

class Tile;

// Water and snow have a little darker areas, so that large surfaces are less even. The tint changes
// smoothly with the place. For grass, see GrassColor.
class SurfaceTint
{
public:
    // NULL: the tile has the same colour everywhere
    static SurfaceTint* get(const Tile* tile);

    // Scales the colour by the tint at x, z. It gets no brighter than it is.
    void apply(float x, float z, float* rgb);

private:
    static SurfaceTint Water, Snow;

    SurfaceTint(float width, float redLoss, float greenLoss, float blueLoss);

    // From 0 to 1
    float getDarkness(float x, float z) const;

    // Of an area, in blocks
    const float width;
    // What the darkest places lose of each channel
    const float loss[3];

    // Blocks next to each other ask for the same corners
    static constexpr int KnownSize = 32;
    struct Known {
        Known() : x(-1), z(-1), darkness(0) {}

        float x, z, darkness;
    } known[KnownSize][KnownSize];
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__SurfaceTint_H__*/
