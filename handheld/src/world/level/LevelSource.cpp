#include "LevelSource.h"

#include "../Facing.h"
#include "tile/Tile.h"

int LevelSource::getClosedSides(int x, int y, int z) {
    const int id = getTile(x, y, z);
    return Tile::closesSides[id] ? Tile::tiles[id]->getClosedSidesAt(this, x, y, z) : 0;
}

bool LevelSource::isOpenAbove(int x, int y, int z) {
    return (getClosedSides(x, y, z) & 1 << Facing::UP) == 0 && (getClosedSides(x, y + 1, z) & 1 << Facing::DOWN) == 0;
}
