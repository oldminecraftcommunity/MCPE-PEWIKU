#pragma once

#include <vector>

// The smaller copies of a tile that are drawn far away
namespace TileCopies {

using Pixels = std::vector<unsigned char>;

// Each half as large as the one before, down to one pixel. pixels: red, green, blue and alpha; side: of the tile.
// Where the tile is cut out, its copies are too, with as large a share of holes. isBlended: it is not cut out, and
// its alpha is that of paint
std::vector<Pixels> make(const unsigned char* pixels, int side, bool isBlended);

} // namespace TileCopies
