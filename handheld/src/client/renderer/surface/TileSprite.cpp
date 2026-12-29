#include "TileSprite.h"

#include "TerrainAtlas.h"
#include "TileMargins.h"

using TerrainAtlas::Columns;
using TerrainAtlas::TileSize;

TileSprite::TileSprite(int tile, Texture texture) {
    int column = tile % Columns, row = tile / Columns;
    int size = TileSize, margin = TileMargins::Margin;
    // The place of this tile in a picture of four
    int insideX = 0, insideY = 0;
    if (TerrainAtlas::isFlowing(tile)) {
        insideX = column % 2 * TileSize;
        insideY = row % 2 * TileSize;
        column -= column % 2;
        row -= row % 2;
        size *= 2;
        margin *= 2;
    }

    if (texture == Texture::Chunks) {
        left = static_cast<float>(column * TileMargins::CellSize + margin + insideX);
        top = static_cast<float>(row * TileMargins::CellSize + margin + insideY);
        lastX = static_cast<float>(size - insideX);
        lastY = static_cast<float>(size - insideY);
        scale = 1.0f / (Columns * TileMargins::CellSize);
    } else {
        // Without margins the next picture begins right at the edge
        constexpr float Gap = 0.01f;
        left = static_cast<float>(column * TileSize + insideX);
        top = static_cast<float>(row * TileSize + insideY);
        lastX = size - insideX - Gap;
        lastY = size - insideY - Gap;
        scale = 1.0f / (Columns * TileSize);
    }
}
