#include "LevelSource.h"

#include "../Facing.h"
#include "CellParts.h"
#include "tile/Tile.h"

int LevelSource::getFilledParts(int x, int y, int z) {
    const int id = getTile(x, y, z);
    return Tile::fillsParts[id] ? Tile::tiles[id]->getFilledPartsAt(this, x, y, z) : 0;
}

bool LevelSource::isOpenAbove(int x, int y, int z) {
    return !CellParts::coverSide(getFilledParts(x, y, z), getFilledParts(x, y + 1, z), Facing::UP);
}
