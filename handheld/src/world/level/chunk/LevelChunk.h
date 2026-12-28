#ifndef NET_MINECRAFT_WORLD_LEVEL_CHUNK__LevelChunk_H__
#define NET_MINECRAFT_WORLD_LEVEL_CHUNK__LevelChunk_H__

//package net.minecraft.world.level.chunk;

#include <algorithm>
#include <vector>
#include <map>
#include "DataLayer.h"
#include "LampLayer.h"
#include "../LevelConstants.h"
#include "../../../util/Random.h"
#include "../CellLight.h"
#include "../TilePos.h"

class Level;
class Entity;
class LightLayer;
class AABB;
class TileEntity;
using EntityList = std::vector<Entity*>;

class LevelChunk
{
public:
    using TEMap = std::map<TilePos, TileEntity*>;
    using TEMapCIterator = TEMap::const_iterator;

    LevelChunk(Level* level, int x, int z);
    LevelChunk(Level* level, unsigned char* blocks, int x, int z);
    virtual ~LevelChunk();

    void init(); // @todo virtual?;

    // For a chunk that may differ from the generated one anywhere: all of it is saved and transferred
    void fillUpdateMap();

    void deleteBlockData();

    virtual bool isAt(int x, int z);

    virtual int getHeightmap(int x, int z);

    // Also starts the light anew, with that of the sky from straight above. LightEngine::chunkAdded adds the rest
    virtual void recalcHeightmap();
    virtual void recalcHeightmapOnly();

    unsigned char* getBlockData() { return blocks; }
    // See Tile::getFilledParts. The index is that of the cell in the block data
    int getFilledParts(int index);

    virtual int getBrightness(const LightLayer& layer, int x, int y, int z);
    virtual int getRawBrightness(int x, int y, int z, int skyDampen);
    virtual CellLight getLight(int x, int y, int z);

    virtual void addEntity(Entity* e);
    virtual void removeEntity(Entity* e);
    virtual void removeEntity(Entity* e, int yc);

    virtual void getEntitiesOfClass(int type, const AABB& bb, EntityList& list);
    virtual void getEntitiesOfType(int entityType, const AABB& bb, EntityList& list);

    //
    // TileEntity
    //
    TileEntity* getTileEntity(int x, int y, int z);
    //bool hasOtherTileEntity(int x, int y, int z, TileEntity* e);
    bool hasTileEntityAt(int x, int y, int z);
    bool hasTileEntityAt(TileEntity* te);
    void addTileEntity(TileEntity* te);
    void setTileEntity(int x, int y, int z, TileEntity* tileEntity);
    void removeTileEntity(int x, int y, int z);

    virtual bool isSkyLit(int x, int y, int z);
    virtual void skyBrightnessChanged();

    virtual void load();
    virtual void unload();

    virtual bool shouldSave(bool force);
    virtual void markUnsaved();

    virtual int countEntities();
    virtual void getEntities(Entity* except, const AABB& bb, std::vector<Entity*>& es);

    virtual int getTile(int x, int y, int z);
    // The ids of the blocks of a column from y0 up to y1, which is left out
    virtual void copyTiles(unsigned char* to, int x, int z, int y0, int y1) const;
    virtual bool setTile(int x, int y, int z, int tile_);
    void setTileRaw(int x, int y, int z, int tile);
    virtual bool setTileAndData(int x, int y, int z, int tile_, int data_);

    virtual int getData(int x, int y, int z);
    virtual void setData(int x, int y, int z, int val);

    // Two bytes for every cell: its tile and its data. Return the place in the bytes after the last one
    virtual int getBlocksAndData(unsigned char* data, int x0, int y0, int z0, int x1, int y1, int z1, int p);
    virtual int setBlocksAndData(const unsigned char* data, int x0, int y0, int z0, int x1, int y1, int z1, int p);

    virtual Random getRandom(long l);

    virtual bool isEmpty();
    const TEMap& getTileEntityMap() const;

private:
    TileEntity* createTileEntity(int x, int y, int z, int tile);

    // What the tile in a cell does to light
    struct TileLight {
        int taken;
        int filledParts;
        int emitted;
    };
    TileLight getTileLight(int x, int y, int z);
    void updateLight(int x, int y, int z, const TileLight& old);
    void markChanged(int x, int y, int z);

    bool isOpenAbove(int index);
    int getFallenLight(int light, int index);
    int findHeight(int x, int from, int z);
    void recalcHeight(int x, int yStart, int z);

public:
    static constexpr int ChunkBlockCount = CHUNK_BLOCK_COUNT;
    static constexpr int ChunkSize = ChunkBlockCount;
    static constexpr int UpdateMapBitShift = 4; // power of (LEVEL_HEIGHT / 8) == 16

    int blocksLength; // ? needed or not? (i.e. are all chunks the same size?)

    bool loaded = false;
    Level* level;
    DataLayer data;
    DataLayer skyLight;
    // In whole levels what lampLight has in full
    DataLayer blockLight;
    LampLayer lampLight;

    char heightmap[CHUNK_COLUMNS];
    // The parts of the columns that have changed since the generation. A guest creates the world by its seed and gets
    // only these.
    unsigned char updateMap[CHUNK_COLUMNS];

    const int x, z;
    const int xt, zt;

    bool terrainPopulated;
    bool unsaved;
    bool dontSave;
    bool createdFromSave;
    bool lastSaveHadEntities;
    long lastSaveTime;

public:
    static constexpr int EntityBlocksArraySize = 128 / 16;
    std::vector<Entity*> entityBlocks[EntityBlocksArraySize];

protected:
    unsigned char* blocks;

    TEMap tileEntities;
};
#endif /*NET_MINECRAFT_WORLD_LEVEL_CHUNK__LevelChunk_H__*/
