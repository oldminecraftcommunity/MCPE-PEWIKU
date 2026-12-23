#include "LiquidTileDynamic.h"

#include "../../../util/Random.h"
#include "../dimension/Dimension.h"
#include "../material/Material.h"
#include "../Level.h"

LiquidTileDynamic::LiquidTileDynamic(int id, const Material* material) : super(id, material), maxCount(0) {}

void LiquidTileDynamic::tick(Level* level, int x, int y, int z, Random* random) {
    int depth = getDepth(level, x, y, z);

    int dropOff = 1;
    if (material == Material::lava && !level->dimension->ultraWarm) dropOff = 2;
    if (material == Material::lava) trySpreadFire(level, x, y, z, random);

    int tickDelay = getTickDelay();
    if (depth > 0) {
        int highest = -100;
        maxCount = 0;
        highest = getHighest(level, x - 1, y, z, highest);
        highest = getHighest(level, x + 1, y, z, highest);
        highest = getHighest(level, x, y, z + 1, highest);
        highest = getHighest(level, x, y, z - 1, highest);

        int newDepth = highest + dropOff;
        if (newDepth >= 8 || highest < 0) {
            newDepth = -1;
        }
        const int above = getDepth(level, x, y + 1, z);
        if (above >= 0) {
            newDepth = above >= 8 ? above : above + 8;
        }
        if (maxCount >= 2 && material == Material::water) {
            // A new spring forms over solid ground or over another spring
            const Material* below = level->getMaterial(x, y - 1, z);
            if (below->isSolid() || (below == material && level->getData(x, y - 1, z) == 0)) {
                newDepth = 0;
            }
        }
        if (material == Material::lava && depth < 8 && newDepth < 8 && newDepth > depth && random->nextInt(4) != 0) {
            tickDelay *= 4;
        }
        if (newDepth == depth) {
            setStatic(level, x, y, z);
        } else {
            depth = newDepth;
            if (depth < 0) {
                level->setTile(x, y, z, 0);
                if (!canSpreadTo(level, x, y - 1, z)) return;
            } else {
                level->setTileAndData(x, y, z, id, depth);
                level->updateNeighborsAt(x, y, z, id);
                level->addToTickNextTick(x, y, z, id, tickDelay);
            }
        }
    } else {
        setStatic(level, x, y, z);
    }

    if (canSpreadTo(level, x, y - 1, z)) {
        if (material == Material::lava && level->getMaterial(x, y - 1, z) == Material::water) {
            level->setTile(x, y - 1, z, Tile::rock->id);
            fizz(level, x, y - 1, z);
            return;
        }
        spread(level, x, y - 1, z, depth >= 8 ? depth : depth + 8);
    } else if (depth == 0 || isWaterBlocking(level, x, y - 1, z)) {
        bool* spreads = getSpread(level, x, y, z);
        const int neighbor = depth >= 8 ? 1 : depth + dropOff;
        if (neighbor >= 8) return;
        if (spreads[0]) trySpreadTo(level, x - 1, y, z, neighbor);
        if (spreads[1]) trySpreadTo(level, x + 1, y, z, neighbor);
        if (spreads[2]) trySpreadTo(level, x, y, z - 1, neighbor);
        if (spreads[3]) trySpreadTo(level, x, y, z + 1, neighbor);
    }
}

int LiquidTileDynamic::getHighest(Level* level, int x, int y, int z, int current) {
    int d = getDepth(level, x, y, z);
    if (d < 0) return current;
    if (d == 0) maxCount++;
    if (d >= 8) {
        d = 0;
    }
    return current < 0 || d < current ? d : current;
}

void LiquidTileDynamic::onPlace(Level* level, int x, int y, int z) {
    super::onPlace(level, x, y, z);
    if (level->getTile(x, y, z) == id) {
        level->addToTickNextTick(x, y, z, id, getTickDelay());
    }
}

void LiquidTileDynamic::setStatic(Level* level, int x, int y, int z) {
    int d = level->getData(x, y, z);
    level->setTileAndDataNoUpdate(x, y, z, id + 1, d);
    level->setTilesDirty(x, y, z, x, y, z);
    level->sendTileUpdated(x, y, z);
}

bool LiquidTileDynamic::canSpreadTo(Level* level, int x, int y, int z) {
    if (y < 0 || !level->hasChunkAt(x, y, z)) return false;
    const Material* target = level->getMaterial(x, y, z);
    if (target == material) return false;
    if (target == Material::lava) return false;
    return !isWaterBlocking(level, x, y, z);
}

bool LiquidTileDynamic::isWaterBlocking(Level* level, int x, int y, int z) {
    int t = level->getTile(x, y, z);
    if (t == 0) return false;
    if (t == Tile::door_wood->id /*|| t == Tile::door_iron->id */ || t == Tile::sign->id || t == Tile::ladder->id ||
        t == Tile::reeds->id) {
        return true;
    }
    const Material* m = Tile::tiles[t]->material;
    if (m->blocksMotion()) return true;
    if (m->isSolid()) return true;
    return false;
}

bool* LiquidTileDynamic::getSpread(Level* level, int x, int y, int z) {
    for (int d = 0; d < 4; d++) {
        dist[d] = 1000;
        int xx = x;
        int yy = y;
        int zz = z;

        if (d == 0) xx--;
        if (d == 1) xx++;
        if (d == 2) zz--;
        if (d == 3) zz++;
        if (isWaterBlocking(level, xx, yy, zz)) {
            continue;
        } else if (level->getMaterial(xx, yy, zz) == material && level->getData(xx, yy, zz) == 0) {
            continue;
        } else {
            if (!isWaterBlocking(level, xx, yy - 1, zz)) {
                dist[d] = 0;
            } else {
                dist[d] = getSlopeDistance(level, xx, yy, zz, 1, d);
            }
        }
    }

    int lowest = dist[0];
    for (int d = 1; d < 4; d++) {
        if (dist[d] < lowest) lowest = dist[d];
    }

    for (int d = 0; d < 4; d++) {
        result[d] = dist[d] == lowest;
    }
    return result;
}

void LiquidTileDynamic::trySpreadTo(Level* level, int x, int y, int z, int neighbor) {
    if (!canSpreadTo(level, x, y, z)) return;

    const int old = level->getTile(x, y, z);
    if (!level->instaTick && old > 0) {
        if (material == Material::lava) {
            fizz(level, x, y, z);
        } else if (old != Tile::topSnow->id && old != Tile::snow->id) {
            Tile::tiles[old]->spawnResources(level, x, y, z, level->getData(x, y, z), 1.0f);
        }
    }
    spread(level, x, y, z, neighbor);
}

void LiquidTileDynamic::spread(Level* level, int x, int y, int z, int depth) {
    level->setTileAndData(x, y, z, id, depth);
    if (level->instaTick) {
        level->updateNeighborsAt(x, y, z, id);
    } else {
        level->addToTickNextTick(x, y, z, id, getTickDelay());
    }
}

int LiquidTileDynamic::getSlopeDistance(Level* level, int x, int y, int z, int pass, int from) {
    int lowest = 1000;
    for (int d = 0; d < 4; d++) {
        if (d == 0 && from == 1) continue;
        if (d == 1 && from == 0) continue;
        if (d == 2 && from == 3) continue;
        if (d == 3 && from == 2) continue;

        int xx = x;
        int yy = y;
        int zz = z;

        if (d == 0) xx--;
        if (d == 1) xx++;
        if (d == 2) zz--;
        if (d == 3) zz++;

        if (isWaterBlocking(level, xx, yy, zz)) {
            continue;
        } else if (level->getMaterial(xx, yy, zz) == material && level->getData(xx, yy, zz) == 0) {
            continue;
        } else {
            if (!isWaterBlocking(level, xx, yy - 1, zz)) {
                return pass;
            } else {
                if (pass < 4) {
                    int v = getSlopeDistance(level, xx, yy, zz, pass + 1, d);
                    if (v < lowest) lowest = v;
                }
            }
        }
    }
    return lowest;
}
