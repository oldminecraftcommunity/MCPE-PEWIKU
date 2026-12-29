#include "TileMargins.h"

#include <algorithm>

#include "TerrainAtlas.h"

namespace {

using TerrainAtlas::TileSize;
constexpr int Channels = 4;

} // namespace

std::vector<unsigned char> TileMargins::makeCell(int tile, const unsigned char* pixels, int side) {
    const int size = side * CellSize / TileSize, margin = (size - side) / 2;
    const bool isRepeated = TerrainAtlas::isFlowing(tile);
    // In the tile, for each row and column of the cell
    std::vector<int> places(size);
    for (int i = 0; i < size; ++i)
        places[i] = isRepeated ? i % side : std::clamp(i - margin, 0, side - 1);

    std::vector<unsigned char> cell(size * size * Channels);
    unsigned char* target = cell.data();
    for (int y : places)
        for (int x : places)
            target = std::copy_n(pixels + (y * side + x) * Channels, Channels, target);
    return cell;
}
