#pragma once

#include <vector>

// Margins around the tiles in TerrainTexture, so that a pixel of the screen never mixes two tiles
namespace TileMargins {

// In pixels of the picture of the blocks: around a tile, and of the tile with them
constexpr int Margin = 8, CellSize = 32;

// A tile with its margins. pixels: of the tile, or of its copy with this side
std::vector<unsigned char> makeCell(int tile, const unsigned char* pixels, int side);

} // namespace TileMargins
