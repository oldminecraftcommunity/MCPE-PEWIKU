#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE_ENTITY__FurnaceTileEntity_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE_ENTITY__FurnaceTileEntity_H__

//package net.minecraft.world.level->tile.entity;

#include "TileEntity.h"
#include "../../../Container.h"
#include "../../../item/ItemInstance.h"

class CompoundTag;
class Player;

class FurnaceTileEntity : public TileEntity, public Container
{
    using super = TileEntity;
    static constexpr int BURN_INTERVAL = 10 * 20;
    static constexpr int NumItems = 3;

public:
    FurnaceTileEntity();
    ~FurnaceTileEntity() override;

    // Container
    ItemInstance* getItem(int slot) override;
    void setItem(int slot, ItemInstance* item) override;
    ItemInstance removeItem(int slot, int count) override;

    std::string getName() const override;
    int getMaxStackSize() const override;
    int getContainerSize() const override;

    bool stillValid(Player* player) override;

    void startOpen() override;
    void stopOpen() override;

    void setContainerChanged();

    // Furnace
    void load(const CompoundTag& tag) override;
    bool save(CompoundTag& tag) override;
    bool shouldSave() override;

    int getBurnProgress(int max);
    int getLitProgress(int max);

    bool isLit();
    bool isFinished() override;
    bool isSlotEmpty(int slot);

    void tick() override;

    void burn();

    static bool isFuel(const ItemInstance& itemInstance);
    static int getBurnDuration(const ItemInstance& itemInstance);

private:
    bool canBurn();

public:
    int litTime = 0;
    int litDuration = 0;
    int tickCount = 0;
    ItemInstance items[NumItems];

    static constexpr int SLOT_INGREDIENT = 0;
    static constexpr int SLOT_FUEL = 1;
    static constexpr int SLOT_RESULT = 2;

private:
    bool _canBeFinished = false;
    bool finished = false;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE_ENTITY__FurnaceTileEntity_H__*/
