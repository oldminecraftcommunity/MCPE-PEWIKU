#pragma once

#include <algorithm>

// One picture of the texture with all blocks. Places in it are in its own pixels, from 0 to TerrainAtlas::TileSize
// with both edges, and become places in the texture only here. Where the texture keeps the picture is known by its
// number, never by a place.
class TileSprite
{
public:
    enum class Texture {
        // terrain.png: pictures side by side
        File,
        // TerrainTexture: each with TileMargins
        Chunks,
    };

    TileSprite(int tile, Texture texture);

    float getU(float x) const { return (left + (std::min)(x, lastX)) * scale; }
    float getV(float y) const { return (top + (std::min)(y, lastY)) * scale; }

private:
    // In pixels of the texture
    float left, top;
    // Of the picture
    float lastX, lastY;
    float scale;
};
