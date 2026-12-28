#pragma once

#include <array>
#include <vector>

#include "../../world/level/Region.h"
#include "../../world/level/tile/Tile.h"

// A region with a copy of the block ids in a cube: a chunk reads each of them many times while it is built
class RenderRegion final : public Region
{
public:
    // x0, y0, z0: the lowest corner of the cube; size: its side
    RenderRegion(Level* level, int x0, int y0, int z0, int size);

    int getTile(int x, int y, int z) override {
        return isCopied(x, y, z) ? tiles[indexOf(x, y, z)] : Region::getTile(x, y, z);
    }

    bool isSolidRenderTile(int x, int y, int z) override { return opaque[getTile(x, y, z)]; }

    // An opaque block between six opaque ones: it has no side to draw. All seven have to be in the cube.
    bool isHidden(int x, int y, int z) const {
        return isOpaque(x, y, z) && isOpaque(x - 1, y, z) && isOpaque(x + 1, y, z) && isOpaque(x, y - 1, z) &&
               isOpaque(x, y + 1, z) && isOpaque(x, y, z - 1) && isOpaque(x, y, z + 1);
    }

private:
    bool isCopied(int x, int y, int z) const {
        return x >= x0 && x < x0 + size && y >= y0 && y < y0 + size && z >= z0 && z < z0 + size;
    }
    int indexOf(int x, int y, int z) const { return ((x - x0) * size + z - z0) * size + y - y0; }
    bool isOpaque(int x, int y, int z) const { return opaque[tiles[indexOf(x, y, z)]]; }

    int x0, y0, z0, size;
    std::vector<unsigned char> tiles;
    // By their ids
    std::array<bool, Tile::NUM_BLOCK_TYPES> opaque;
};
