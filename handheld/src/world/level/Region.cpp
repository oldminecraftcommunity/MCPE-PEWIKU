#include "Region.h"
#include "chunk/LevelChunk.h"
#include "material/Material.h"
#include "tile/Tile.h"
#include "Level.h"

Region::Region(Level* level, int x1, int y1, int z1, int x2, int y2, int z2) {
    this->level = level;

    xc1 = x1 >> 4;
    zc1 = z1 >> 4;
    int xc2 = x2 >> 4;
    int zc2 = z2 >> 4;

    size_x = xc2 - xc1 + 1;
    size_z = zc2 - zc1 + 1;
    chunks = new LevelChunk**[size_x];
    for (int i = 0; i < size_x; ++i)
        chunks[i] = new LevelChunk*[size_z];

    for (int xc = xc1; xc <= xc2; xc++) {
        for (int zc = zc1; zc <= zc2; zc++) {
            chunks[xc - xc1][zc - zc1] = level->getChunk(xc, zc);
        }
    }
}

Region::~Region() {
    for (int i = 0; i < size_x; ++i)
        delete[] chunks[i];
    delete[] chunks;
}

int Region::getTile(int x, int y, int z) {
    if (y < 0) return 0;
    if (y >= Level::DEPTH) return 0;

    int xc = (x >> 4) - xc1;
    int zc = (z >> 4) - zc1;

    if (xc < 0 || xc >= size_x || zc < 0 || zc >= size_z) {
        return 0;
    }

    LevelChunk* lc = chunks[xc][zc];
    if (lc == nullptr) return 0;

    return lc->getTile(x & 15, y, z & 15);
}

bool Region::isEmptyTile(int x, int y, int z) {
    //return getTile(x, y, z) == 0; //@todo?
    return Tile::tiles[getTile(x, y, z)] == nullptr;
}

//TileEntity getTileEntity(int x, int y, int z) {
//    int xc = (x >> 4) - xc1;
//    int zc = (z >> 4) - zc1;

//    return chunks[xc][zc].getTileEntity(x & 15, y, z & 15);
//}

CellLight Region::getLightInCell(int x, int y, int z) {
    if (y < 0) return CellLight();
    if (y >= Level::DEPTH) return CellLight(0, Level::MAX_BRIGHTNESS);
    return chunks[(x >> 4) - xc1][(z >> 4) - zc1]->getLight(x & 15, y, z & 15);
}

int Region::getData(int x, int y, int z) {
    if (y < 0) return 0;
    if (y >= Level::DEPTH) return 0;
    int xc = (x >> 4) - xc1;
    int zc = (z >> 4) - zc1;

    return chunks[xc][zc]->getData(x & 15, y, z & 15);
}

const Material* Region::getMaterial(int x, int y, int z) {
    int t = getTile(x, y, z);
    if (t == 0) return Material::air;
    return Tile::tiles[t]->material;
}

bool Region::isSolidBlockingTile(int x, int y, int z) {
    Tile* tile = Tile::tiles[getTile(x, y, z)];
    if (tile == nullptr) return false;
    return tile->material->isSolidBlocking() && tile->isCubeShaped();
}

bool Region::isSolidRenderTile(int x, int y, int z) {
    Tile* tile = Tile::tiles[getTile(x, y, z)];
    if (tile == nullptr) return false;
    return tile->isSolidRender();
}

Biome* Region::getBiome(int x, int z) {
    return level->getBiome(x, z);
}

//BiomeSource getBiomeSource() {
//    return level.getBiomeSource();
//}
