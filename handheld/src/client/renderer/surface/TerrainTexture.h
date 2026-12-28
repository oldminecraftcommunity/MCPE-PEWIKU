#pragma once

#include "../gles.h"

// The picture of the blocks as the chunks are drawn with it: with TileMargins, and TileCopies for the distance
class TerrainTexture
{
public:
    bool isMade() const { return texture != 0; }

    // pixels: of TerrainAtlas
    void make(const unsigned char* pixels);
    // isSmooth: for ChunkShader::setSmoothPixels
    void bind(bool isSmooth);
    // pixels: of this tile alone
    void updateTile(int tile, const unsigned char* pixels);
    void clear();

private:
    void setFilters(bool isSmooth);

    GLuint texture = 0;
    bool isSmooth = false;
};
