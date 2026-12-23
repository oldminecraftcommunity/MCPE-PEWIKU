#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE_ENTITY__TileEntity_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE_ENTITY__TileEntity_H__

//package net.minecraft.world.level->tile.entity;

#include "../Tile.h"
#include <map>
#include <vector>
#include "TileEntityRendererId.h"

class Level;
class TileEntity;
class CompoundTag;
class Packet;

class TileEntityType
{
public:
    static constexpr int Undefined = 0;
    static constexpr int Furnace = 1;
    static constexpr int Chest = 2;
    static constexpr int NetherReactor = 3;
    static constexpr int Sign = 4;
};

class TileEntityFactory
{
public:
    static TileEntity* createTileEntity(int type);
};

class TileEntity
{
    using MapIdType = std::map<std::string, int>;
    using MapTypeId = std::map<int, std::string>;

    static int _runningId;

public:
    static void initTileEntities();
    static void teardownTileEntities();

    TileEntity(int tileEntityType);
    virtual ~TileEntity() = default;

    virtual bool shouldSave() = 0;
    virtual void load(const CompoundTag& tag);
    virtual bool save(CompoundTag& tag);

    virtual void tick() {}
    virtual bool isFinished();

    static TileEntity* loadStatic(const CompoundTag& tag);

    virtual void setLevelAndPos(Level* level, int x, int y, int z);

    int getData() const;
    void setData(int data);

    void setChanged();

    float distanceToSqr(float xPlayer, float yPlayer, float zPlayer);

    Tile* getTile() const;

    // What the other side of the network needs to know, NULL if nothing
    virtual Packet* getUpdatePacket();
    virtual void onUpdatePacket(const CompoundTag& tag) {}

    bool isRemoved() const;
    virtual void setRemoved();
    void clearRemoved();

    // Closes the screens of the players who look inside
    void closeMenus();

    virtual void triggerEvent(int b0, int b1);
    // Another block or its data changed next to this one, only on the host
    virtual void onNeighborChanged(int xSource, int ySource, int zSource) {}

    bool isType(int Type);
    static bool isType(TileEntity* te, int Type);

public:
    Level* level = nullptr;
    int x, y, z;

    int type;
    int runningId;

    bool clientSideOnly = false;

    TileEntityRendererId rendererId = TR_DEFAULT_RENDERER;

protected:
    bool remove = false;

private:
    static MapIdType idClassMap;
    static MapTypeId classIdMap;
    static void setId(int type, const std::string& id);
};

int partitionTileEntities(
    const std::vector<TileEntity*>& in, std::vector<TileEntity*>& keep, std::vector<TileEntity*>& dontKeep
);

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE_ENTITY__TileEntity_H__*/
