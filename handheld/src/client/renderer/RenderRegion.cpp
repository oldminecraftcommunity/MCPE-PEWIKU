#include "RenderRegion.h"

#include <algorithm>

#include "../../world/level/Level.h"
#include "../../world/level/LevelConstants.h"
#include "../../world/level/chunk/LevelChunk.h"

RenderRegion::RenderRegion(Level* level, int x0, int y0, int z0, int size)
    : Region(level, x0, y0, z0, x0 + size, y0 + size, z0 + size),
      x0(x0),
      y0(y0),
      z0(z0),
      size(size),
      tiles(size * size * size) {
    const int bottom = (std::max)(y0, 0);
    const int top = (std::min)(y0 + size, LEVEL_HEIGHT);
    for (int x = x0; x < x0 + size; ++x)
        for (int z = z0; z < z0 + size; ++z)
            level->getChunk(x >> 4, z >> 4)->copyTiles(&tiles[indexOf(x, bottom, z)], x & 15, z & 15, bottom, top);

    // Tile::solid does not follow the leaves, which change with the graphics option
    std::ranges::transform(Tile::tiles, opaque.begin(), [](Tile* tile) { return tile && tile->isSolidRender(); });
}
