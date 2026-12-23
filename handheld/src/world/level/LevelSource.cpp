#include "LevelSource.h"

#include "../Facing.h"
#include "Level.h"
#include "tile/StairTile.h"
#include "tile/StoneSlabTile.h"
#include "tile/Tile.h"

CellLight LevelSource::getLight(int x, int y, int z) {
    const int id = getTile(x, y, z);
    if (Tile::solid[id] || Tile::lightBlock[id] != 255) return getLightInCell(x, y, z);

    // No light gets into the cell of a slab, of stairs or of farmland, but there is open space in it. The block
    // covers the lower or the upper side of the cell.
    const int upperBit = id == Tile::farmland->id        ? 0
                         : id == Tile::stoneSlabHalf->id ? (int)StoneSlabTile::TOP_SLOT_BIT
                                                         : (int)StairTile::UPSIDEDOWN_BIT;
    const int covered = (getData(x, y, z) & upperBit) != 0 ? Facing::UP : Facing::DOWN;
    CellLight light;
    for (int face = 0; face < 6; ++face)
        if (face != covered)
            light = CellLight::brighter(
                light, getLightInCell(x + Facing::STEP_X[face], y + Facing::STEP_Y[face], z + Facing::STEP_Z[face])
            );
    return light;
}
