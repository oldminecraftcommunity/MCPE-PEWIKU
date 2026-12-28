#include "TileMargins.h"

#include <algorithm>

#include "TerrainAtlas.h"

namespace {

using TerrainAtlas::Columns;
using TerrainAtlas::TileSize;
constexpr int Channels = 4;

// The sides of water and lava. Their picture turns over four tiles, see TileRenderer::tesselateWaterInWorld
bool isFlowing(int column, int row) {
    return column >= 14 && row >= 12;
}

} // namespace

void TileMargins::place(float& u, float& v) {
    constexpr float Tolerance = 1e-4f;
    int column = static_cast<int>(u * Columns + Tolerance), row = static_cast<int>(v * Columns + Tolerance);
    int margin = Margin;
    if (isFlowing(column, row)) {
        // One tile twice as large
        column &= ~1;
        row &= ~1;
        margin *= 2;
    }
    const auto toPlace = [margin](float place, int tile) {
        return (tile * CellSize + margin + (place * Columns - tile) * TileSize) / (Columns * CellSize);
    };
    u = toPlace(u, column);
    v = toPlace(v, row);
}

std::vector<unsigned char> TileMargins::makeCell(int tile, const unsigned char* pixels, int side) {
    const int size = side * CellSize / TileSize, margin = (size - side) / 2;
    const bool isRepeated = isFlowing(tile % Columns, tile / Columns);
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
