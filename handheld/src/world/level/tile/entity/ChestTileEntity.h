#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE_ENTITY__ChestTileEntity_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE_ENTITY__ChestTileEntity_H__

//package net.minecraft.world.level->tile.entity;

#include "TileEntity.h"
#include "../../../inventory/FillingContainer.h"
#include "../../../item/ItemInstance.h"
#include <string>

class CompoundTag;
class Player;

// Two chests side by side make a large one. Each half keeps and saves its own items. The main half holds the
// first slots, counts who looks inside and draws the model of both.
class ChestTileEntity : public TileEntity, public FillingContainer
{
    using super = TileEntity;

public:
    ChestTileEntity();

    int getContainerSize() const override;
    int getMaxStackSize() const override;
    std::string getName() const override;

    bool shouldSave() override;
    void load(const CompoundTag& tag) override;
    bool save(CompoundTag& tag) override;

    // The guests need only the pair, the items come when they open the chest
    Packet* getUpdatePacket() override;
    void onUpdatePacket(const CompoundTag& tag) override;

    void tick() override;
    void triggerEvent(int b0, int b1) override;
    void onNeighborChanged(int xSource, int ySource, int zSource) override;
    void setRemoved() override;

    bool stillValid(Player* player) override;

    bool canOpen() const;
    // Lifts the lid, the items show up a moment later. Only on the host
    void openBy(const Player* player);
    void startOpen() override;
    void stopOpen() override;
    // From 0 to 1
    float getOpenness(float a) const;

    const ChestTileEntity* getPair() const { return pair; }
    bool isMain() const { return isMainHalf; }
    void unpair();

protected:
    const ItemList& getSlotList(int& slot) const override;

private:
    static constexpr int HalfSize = 9 * 3;

    bool isBlocked() const;
    bool canPairWith(TileEntity* other) const;
    void pairWith(ChestTileEntity* second);
    void savePair(CompoundTag& tag) const;
    void loadPair(const CompoundTag& tag);

    void tickOpening();
    void tickLid();
    void playLidSound(const std::string& name);

    ChestTileEntity* pair;
    bool isMainHalf;
    // The saved place of the second half, until it is found
    bool isPairSaved;
    int xPair, zPair;

    int openCount;
    float openness, oOpenness;
    int openerId, openDelay;
    int syncDelay;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE_ENTITY__ChestTileEntity_H__*/
