#include "LevelChunk.h"
#include "../LightLayer.h"
#include "../tile/Tile.h"
#include "../Level.h"
#include "../dimension/Dimension.h"
#include "../../Facing.h"
#include "../../phys/AABB.h"
#include "../../entity/Entity.h"
#include "../TilePos.h"
#include "../tile/entity/TileEntity.h"
#include "../tile/EntityTile.h"
#include "../LevelConstants.h"
#include <algorithm>

LevelChunk::LevelChunk(Level* level, int x, int z)
    : level(level), x(x), z(z), xt(x * CHUNK_WIDTH), zt(z * CHUNK_DEPTH) {
    init();
}

LevelChunk::LevelChunk(Level* level, unsigned char* blocks, int x, int z)
    : blocksLength(ChunkBlockCount),
      level(level),
      data(ChunkBlockCount),
      skyLight(ChunkBlockCount),
      blockLight(ChunkBlockCount),
      x(x),
      z(z),
      xt(x * CHUNK_WIDTH),
      zt(z * CHUNK_DEPTH),
      blocks(blocks) {
    init();
}

LevelChunk::~LevelChunk() {
    //delete blocks;
}

void LevelChunk::init() {
    terrainPopulated = false;
    dontSave = false;
    unsaved = false;
    lastSaveHadEntities = false;
    createdFromSave = false;
    lastSaveTime = 0;
    memset(heightmap, 0, 256);
    memset(updateMap, 0, 256);
}

/*public*/
bool LevelChunk::setTileAndData(int x, int y, int z, int tile_, int data_) {

    int tile = tile_ & 0xff;

    int old = blocks[x << 11 | z << 7 | y];
    if (old == tile && data.get(x, y, z) == data_) return false;
    const TileLight oldLight = getTileLight(x, y, z);
    int xOffs = xt + x;
    int zOffs = zt + z;
    blocks[x << 11 | z << 7 | y] = (unsigned char)tile;
    if (old != 0) {
        if (level->runsTiles()) {
            Tile::tiles[old]->onRemove(level, xOffs, y, zOffs);
        } else if (old != tile && Tile::isEntityTile[old]) {
            level->removeTileEntity(xOffs, y, zOffs);
        }
    }
    data.set(x, y, z, data_);

    updateLight(x, y, z, oldLight);

    if (level->runsTiles()) {
        if (tile != 0) Tile::tiles[tile]->onPlace(level, xOffs, y, zOffs);
    } else if (old != tile && Tile::isEntityTile[tile]) {
        createTileEntity(x, y, z, tile);
    }

    this->unsaved = true;
    this->updateMap[x | (z << 4)] |= (1 << (y >> UpdateMapBitShift));
    return true;
}

/*public*/
bool LevelChunk::setTile(int x, int y, int z, int tile_) {

    int tile = tile_ & 0xff;

    int old = blocks[x << 11 | z << 7 | y] & 0xff;
    if (old == tile_) return false;
    const TileLight oldLight = getTileLight(x, y, z);
    int xOffs = xt + x;
    int zOffs = zt + z;
    blocks[x << 11 | z << 7 | y] = (unsigned char)(tile & 0xff);
    if (old != 0) {
        Tile::tiles[old]->onRemove(level, xOffs, y, zOffs);
    }
    data.set(x, y, z, 0);

    updateLight(x, y, z, oldLight);

    if (level->runsTiles()) {
        if (tile_ != 0) Tile::tiles[tile_]->onPlace(level, xOffs, y, zOffs);
    } else if (Tile::isEntityTile[tile]) {
        createTileEntity(x, y, z, tile);
    }

    this->unsaved = true;
    this->updateMap[x | (z << 4)] |= (1 << (y >> UpdateMapBitShift));
    return true;
}

void LevelChunk::setTileRaw(int x, int y, int z, int tile) {
    blocks[x << 11 | z << 7 | y] = static_cast<unsigned char>(tile);
}

/*public*/
int LevelChunk::getData(int x, int y, int z) {
    return data.get(x, y, z);
}

int LevelChunk::getClosedSides(int index) {
    const int tile = blocks[index];
    return Tile::closesSides[tile] ? Tile::tiles[tile]->getClosedSides(data.get(index)) : 0;
}

// Whether light passes between the cell and the one above it
bool LevelChunk::isOpenAbove(int index) {
    if ((getClosedSides(index) & 1 << Facing::UP) != 0) return false;
    const bool isTop = index % LEVEL_HEIGHT == LEVEL_HEIGHT - 1;
    return isTop || (getClosedSides(index + 1) & 1 << Facing::DOWN) == 0;
}

// What the cell gets of the light in the one above it
int LevelChunk::getFallenLight(int light, int index) {
    if (!isOpenAbove(index)) return 0;
    return (std::max)(0, light - (std::max)(1, Tile::lightBlock[blocks[index]]));
}

// The lowest cell in the open sky, if the one at the start is there. LEVEL_HEIGHT is above the world
int LevelChunk::findHeight(int x, int from, int z) {
    const int column = x << 11 | z << 7;
    int y = from;
    int tile = y < LEVEL_HEIGHT ? blocks[column + y] : 0;
    while (y > 0) {
        const int below = blocks[column + y - 1];
        if (Tile::lightBlock[below] != 0) break;
        // This goes through all the air of a world, so most cells have to be quick
        const bool hasClosedSide = Tile::closesSides[tile] || Tile::closesSides[below];
        if (hasClosedSide && !isOpenAbove(column + y - 1)) break;
        tile = below;
        --y;
    }
    return y;
}

/*public*/
void LevelChunk::recalcHeightmapOnly() {
    for (int x = 0; x < 16; x++)
        for (int z = 0; z < 16; z++)
            heightmap[z << 4 | x] = (char)findHeight(x, LEVEL_HEIGHT, z);

    //this->unsaved = true;
}

/*public?*/
void LevelChunk::recalcHeightmap() {
    recalcHeightmapOnly();

    skyLight.setAll(0);
    blockLight.setAll(0);
    if (level->dimension->hasCeiling) return;

    for (int x = 0; x < 16; x++)
        for (int z = 0; z < 16; z++) {
            const int height = getHeightmap(x, z);
            for (int y = height; y < Level::DEPTH; y++)
                skyLight.set(x, y, z, Level::MAX_BRIGHTNESS);

            int light = Level::MAX_BRIGHTNESS;
            for (int y = height - 1; y >= 0; y--) {
                light = getFallenLight(light, x << 11 | z << 7 | y);
                if (light == 0) break;
                skyLight.set(x, y, z, light);
            }
        }
}

LevelChunk::TileLight LevelChunk::getTileLight(int x, int y, int z) {
    const int index = x << 11 | z << 7 | y;
    const int tile = blocks[index];
    return {Tile::lightBlock[tile], getClosedSides(index), Tile::lightEmission[tile]};
}

// The tile or its data have just changed
/*private*/
void LevelChunk::updateLight(int x, int y, int z, const TileLight& old) {
    LightEngine& engine = level->lightEngine;
    const int xOffs = xt + x;
    const int zOffs = zt + z;

    const TileLight now = getTileLight(x, y, z);
    const bool blocksAnother = now.taken != old.taken || now.closedSides != old.closedSides;
    if (blocksAnother && !level->dimension->hasCeiling) {
        if (y >= getHeightmap(x, z) - 1) recalcHeight(x, y + 1, z);
        engine.cellChanged(LightLayer::Sky, xOffs, y, zOffs);
    }
    if (blocksAnother || now.emitted != old.emitted) engine.cellChanged(LightLayer::Block, xOffs, y, zOffs);
}

/*private*/
void LevelChunk::recalcHeight(int x, int yStart, int z) {
    const int yOld = getHeightmap(x, z);
    int y = findHeight(x, (std::max)(yStart, yOld), z);
    if (y == yOld) return;

    const int xOffs = xt + x;
    const int zOffs = zt + z;
    level->lightColumnChanged(xOffs, zOffs, y, yOld);
    heightmap[z << 4 | x] = (char)y;

    LightEngine& engine = level->lightEngine;
    for (int yy = y; yy < yOld; yy++)
        engine.set(LightLayer::Sky, xOffs, yy, zOffs, Level::MAX_BRIGHTNESS);
    for (int yy = yOld; yy < y; yy++)
        engine.set(LightLayer::Sky, xOffs, yy, zOffs, 0);

    int light = Level::MAX_BRIGHTNESS;
    while (y > 0 && light > 0) {
        y--;
        light = getFallenLight(light, x << 11 | z << 7 | y);
        engine.set(LightLayer::Sky, xOffs, y, zOffs, light);
    }

    //this->unsaved = true;
}

/*public*/
void LevelChunk::skyBrightnessChanged() {
    //  int x0 = xt;
    //    int y0 = this->minHeight - 16;
    //    int z0 = zt;
    //    int x1 = xt + 16;
    //    int y1 = Level::DEPTH - 1;
    //    int z1 = zt + 16;

    //level->setTilesDirty(x0, y0, z0, x1, y1, z1);
}

/*public*/
bool LevelChunk::shouldSave(bool force) {
    if (dontSave) return false;
    /*
    if (force) {
        if (lastSaveHadEntities && level->getTime() != lastSaveTime) return true;
    } else {
        if (lastSaveHadEntities && level->getTime() >= lastSaveTime + 20 * 30) return true;
    }
    */

    return unsaved;
}

/*public*/
Random LevelChunk::getRandom(long l) {
    return /*new*/ Random((level->getSeed() + x * x * 4987142 + x * 5947611 + z * z * 4392871l + z * 389711) ^ l);
}

void LevelChunk::clearUpdateMap() {
    memset(updateMap, 0x0, 256);
    unsaved = false;
}

void LevelChunk::fillUpdateMap() {
    memset(updateMap, 0xff, sizeof(updateMap));
    unsaved = true;
}

void LevelChunk::deleteBlockData() {
    delete[] blocks;
    blocks = nullptr;
}

bool LevelChunk::isAt(int x, int z) {
    return x == this->x && z == this->z;
}

int LevelChunk::getHeightmap(int x, int z) {
    return heightmap[z << 4 | x] & 0xff;
}

int LevelChunk::getTile(int x, int y, int z) {
    return blocks[x << 11 | z << 7 | y] & 0xff;
}

void LevelChunk::setData(int x, int y, int z, int val) {
    const TileLight oldLight = getTileLight(x, y, z);
    this->unsaved = true;
    data.set(x, y, z, val);
    updateLight(x, y, z, oldLight);
}

int LevelChunk::getBrightness(const LightLayer& layer, int x, int y, int z) {
    if (&layer == &LightLayer::Sky)
        return skyLight.get(x, y, z);
    else if (&layer == &LightLayer::Block)
        return blockLight.get(x, y, z);
    else
        return 0;
}

int LevelChunk::getRawBrightness(int x, int y, int z, int skyDampen) {
    int light = skyLight.get(x, y, z);
    light -= skyDampen;
    int block = blockLight.get(x, y, z);
    if (block > light) light = block;

    return light;
}

CellLight LevelChunk::getLight(int x, int y, int z) {
    return CellLight((float)blockLight.get(x, y, z), (float)skyLight.get(x, y, z));
}

void LevelChunk::addEntity(Entity* e) {
    lastSaveHadEntities = true;

    int xc = Mth::floor(e->x / 16);
    int zc = Mth::floor(e->z / 16);
    if (xc != this->x || zc != this->z) {
        LOGE("ERR: WRONG LOCATION : {}, {}, {}, {}", xc, x, zc, z);
        //Thread.dumpStack();
    }
    int yc = Mth::floor(e->y / 16);
    if (yc < 0) yc = 0;
    if (yc >= EntityBlocksArraySize) yc = EntityBlocksArraySize - 1;
    e->inChunk = true;
    e->xChunk = x;
    e->yChunk = yc;
    e->zChunk = z;
    entityBlocks[yc].push_back(e);
}

void LevelChunk::removeEntity(Entity* e) {
    removeEntity(e, e->yChunk);
}

void LevelChunk::removeEntity(Entity* e, int yc) {
    if (yc < 0) yc = 0;
    if (yc >= EntityBlocksArraySize) yc = EntityBlocksArraySize - 1;

    EntityList::iterator newEnd = std::remove(entityBlocks[yc].begin(), entityBlocks[yc].end(), e);
    entityBlocks[yc].erase(newEnd, entityBlocks[yc].end());
}

bool LevelChunk::isSkyLit(int x, int y, int z) {
    return y >= (heightmap[z << 4 | x] & 0xff);
}

void LevelChunk::load() {
    // add entities and tile-entities to the level global list

    loaded = true;

    // tile-entities
    for (TEMap::iterator it = tileEntities.begin(); it != tileEntities.end(); ++it) {
        TileEntity* te = it->second;
        std::vector<TileEntity*>::iterator vit = std::find(level->tileEntities.begin(), level->tileEntities.end(), te);
        if (vit == level->tileEntities.end()) {
            level->tileEntities.push_back(te);
        }
    }

    // entities
    for (int i = 0; i < EntityBlocksArraySize; i++) {
        for (unsigned int j = 0; j < entityBlocks[i].size(); j++) {
            level->addEntity(entityBlocks[i][j]);
        }
    }
}

void LevelChunk::unload() {
    // remove entities and tile-entities from the level global list

    loaded = false;

    // tile-entities
    for (TEMap::iterator it = tileEntities.begin(); it != tileEntities.end(); ++it) {
        TileEntity* te = it->second;
        std::vector<TileEntity*>::iterator vit = std::find(level->tileEntities.begin(), level->tileEntities.end(), te);
        if (vit != level->tileEntities.end()) {
            level->tileEntities.erase(vit);
        }
    }

    // entities
    for (int i = 0; i < EntityBlocksArraySize; i++) {
        for (unsigned int j = 0; j < entityBlocks[i].size(); j++) {
            level->removeEntity(entityBlocks[i][j]);
        }
    }
}

void LevelChunk::markUnsaved() {
    this->unsaved = true;
}

void LevelChunk::getEntities(Entity* except, const AABB& bb, std::vector<Entity*>& es) {
    int yc0 = Mth::floor((bb.y0 - 2) / 16);
    int yc1 = Mth::floor((bb.y1 + 2) / 16);
    if (yc0 < 0) yc0 = 0;
    if (yc1 >= EntityBlocksArraySize) yc1 = EntityBlocksArraySize - 1;
    for (int yc = yc0; yc <= yc1; yc++) {
        std::vector<Entity*>& entities = entityBlocks[yc];
        for (unsigned int i = 0; i < entities.size(); i++) {
            Entity* e = entities[i];
            if (e != except && e->bb.intersects(bb)) {
                es.push_back(e);
            }
        }
    }
}

void LevelChunk::getEntitiesOfType(int entityType, const AABB& bb, EntityList& list) {
    int yc0 = Mth::floor((bb.y0 - 2) / 16);
    int yc1 = Mth::floor((bb.y1 + 2) / 16);
    if (yc0 < 0) {
        yc0 = 0;
    } else if (yc0 >= EntityBlocksArraySize) {
        yc0 = EntityBlocksArraySize - 1;
    }
    if (yc1 >= EntityBlocksArraySize) {
        yc1 = EntityBlocksArraySize - 1;
    } else if (yc1 < 0) {
        yc1 = 0;
    }
    for (int yc = yc0; yc <= yc1; yc++) {
        std::vector<Entity*>& entities = entityBlocks[yc];
        for (unsigned int i = 0; i < entities.size(); i++) {
            Entity* e = entities[i];
            if (e->getEntityTypeId() == entityType) list.push_back(e);
            //if (baseClass.isAssignableFrom(e.getClass()) && e.bb.intersects(bb)) es.add(e);
        }
    }
}

void LevelChunk::getEntitiesOfClass(int type, const AABB& bb, EntityList& list) {
    int yc0 = Mth::floor((bb.y0 - 2) / 16);
    int yc1 = Mth::floor((bb.y1 + 2) / 16);
    if (yc0 < 0) {
        yc0 = 0;
    } else if (yc0 >= EntityBlocksArraySize) {
        yc0 = EntityBlocksArraySize - 1;
    }
    if (yc1 >= EntityBlocksArraySize) {
        yc1 = EntityBlocksArraySize - 1;
    } else if (yc1 < 0) {
        yc1 = 0;
    }
    for (int yc = yc0; yc <= yc1; yc++) {
        std::vector<Entity*>& entities = entityBlocks[yc];
        for (unsigned int i = 0; i < entities.size(); i++) {
            Entity* e = entities[i];
            if (e->getCreatureBaseType() == type) list.push_back(e);
            //if (baseClass.isAssignableFrom(e.getClass()) && e.bb.intersects(bb)) es.add(e);
        }
    }
}

int LevelChunk::countEntities() {
    int entityCount = 0;
    for (int yc = 0; yc < EntityBlocksArraySize; yc++) {
        entityCount += static_cast<int>(entityBlocks[yc].size());
    }
    return entityCount;
}

//@note: @todo @te Verify
TileEntity* LevelChunk::getTileEntity(int x, int y, int z) {
    TilePos pos(x, y, z);
    TEMap::iterator cit = tileEntities.find(pos);
    TileEntity* tileEntity = nullptr;
    if (cit == tileEntities.end()) {
        int t = getTile(x, y, z);
        if (t <= 0 || !Tile::isEntityTile[t]) return nullptr;

        tileEntity = createTileEntity(x, y, z, t);
    } else {
        tileEntity = cit->second;
    }
    if (tileEntity != nullptr && tileEntity->isRemoved()) {
        tileEntities.erase(cit);
        return nullptr;
    }

    return tileEntity;
}

TileEntity* LevelChunk::createTileEntity(int x, int y, int z, int tile) {
    TileEntity* te = static_cast<EntityTile*>(Tile::tiles[tile])->newTileEntity();
    level->setTileEntity(xt + x, y, zt + z, te);
    return te;
}

bool LevelChunk::hasTileEntityAt(int x, int y, int z) {
    return tileEntities.find(TilePos(x, y, z)) != tileEntities.end();
}
bool LevelChunk::hasTileEntityAt(TileEntity* te) {
    return tileEntities.find(TilePos(te->x & 15, te->y, te->z & 15)) != tileEntities.end();
}

void LevelChunk::addTileEntity(TileEntity* te) {

    int xx = te->x - xt;
    int yy = te->y;
    int zz = te->z - zt;
    setTileEntity(xx, yy, zz, te);

    if (loaded) {
        level->tileEntities.push_back(te);
    }
}

void LevelChunk::setTileEntity(int x, int y, int z, TileEntity* tileEntity) {
    tileEntity->setLevelAndPos(level, xt + x, y, zt + z);
    int t = getTile(x, y, z);
    if (t == 0 || !Tile::isEntityTile[t]) {
        LOGW(
            "Attempted to place a tile entity where there was no entity tile! {}, {}, {}\n", tileEntity->x,
            tileEntity->y, tileEntity->z
        );
        return;
    }

    tileEntity->clearRemoved();
    tileEntities.insert(std::make_pair(TilePos(x, y, z), tileEntity));
}

void LevelChunk::removeTileEntity(int x, int y, int z) {
    if (loaded) {
        TilePos pos(x, y, z);
        TEMap::iterator cit = tileEntities.find(pos);
        if (cit != tileEntities.end()) {
            cit->second->setRemoved();

            cit->second->closeMenus();
            tileEntities.erase(cit);
        }
    }
}

void LevelChunk::copyTiles(unsigned char* to, int x, int z, int y0, int y1) const {
    std::copy_n(blocks + (x << 11 | z << 7 | y0), y1 - y0, to);
}

int LevelChunk::getBlocksAndData(unsigned char* data, int x0, int y0, int z0, int x1, int y1, int z1, int p) {
    int len = y1 - y0;
    for (int x = x0; x < x1; x++)
        for (int z = z0; z < z1; z++) {
            int slot = x << 11 | z << 7 | y0;
            memcpy(data + p, blocks + slot, len); //System.arraycopy(blocks, slot, data, p, len);
            p += len;
        }

    len = (y1 - y0) / 2;
    for (int x = x0; x < x1; x++)
        for (int z = z0; z < z1; z++) {
            int slot = (x << 11 | z << 7 | y0) >> 1;
            memcpy(data + p, this->data.data + slot, len); //System.arraycopy(this->data.data, slot, data, p, len);
            p += len;
        }

    //len = (y1 - y0) / 2;
    for (int x = x0; x < x1; x++)
        for (int z = z0; z < z1; z++) {
            int slot = (x << 11 | z << 7 | y0) >> 1;
            memcpy(data + p, blockLight.data + slot, len); //System.arraycopy(blockLight.data, slot, data, p, len);
            p += len;
        }

    //len = (y1 - y0) / 2;
    for (int x = x0; x < x1; x++)
        for (int z = z0; z < z1; z++) {
            int slot = (x << 11 | z << 7 | y0) >> 1;
            memcpy(data + p, skyLight.data + slot, len); //System.arraycopy(skyLight.data, slot, data, p, len);
            p += len;
        }

    return p;
}

int LevelChunk::setBlocksAndData(unsigned char* data, int x0, int y0, int z0, int x1, int y1, int z1, int p) {
    int len = y1 - y0;
    for (int x = x0; x < x1; x++)
        for (int z = z0; z < z1; z++) {
            int slot = x << 11 | z << 7 | y0;
            memcpy(blocks + slot, data + p, len); //System.arraycopy(data, p, blocks, slot, len);
            p += len;
        }

    len = (y1 - y0) / 2;
    for (int x = x0; x < x1; x++)
        for (int z = z0; z < z1; z++) {
            int slot = (x << 11 | z << 7 | y0) >> 1;
            memcpy(this->data.data + slot, data + p, len); //System.arraycopy(data, p, this->data.data, slot, len);
            p += len;
        }

    recalcHeightmapOnly();

    //len = (y1 - y0) / 2;
    for (int x = x0; x < x1; x++)
        for (int z = z0; z < z1; z++) {
            int slot = (x << 11 | z << 7 | y0) >> 1;
            memcpy(blockLight.data + slot, data + p, len); //System.arraycopy(data, p, blockLight.data, slot, len);
            p += len;
        }

    //len = (y1 - y0) / 2;
    for (int x = x0; x < x1; x++)
        for (int z = z0; z < z1; z++) {
            int slot = (x << 11 | z << 7 | y0) >> 1;
            memcpy(skyLight.data + slot, data + p, len); //System.arraycopy(data, p, skyLight.data, slot, len);
            p += len;
        }

    return p;
}

bool LevelChunk::isEmpty() {
    return false;
}

const LevelChunk::TEMap& LevelChunk::getTileEntityMap() const {
    return tileEntities;
}
