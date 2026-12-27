#ifndef NET_MINECRAFT_CLIENT_PLAYER__LocalPlayer_H__
#define NET_MINECRAFT_CLIENT_PLAYER__LocalPlayer_H__

//package net.minecraft.client.player;

#include "InventoryMirror.h"
#include "input/IMoveInput.h"
#include "../User.h"
#include "../../platform/input/Keyboard.h"
#include "../../util/SmoothFloat.h"
#include "../../world/entity/player/Player.h"

class Minecraft;
class Stat;
class CompoundTag;

class LocalPlayer : public Player
{
    using super = Player;

public:
    LocalPlayer(Minecraft* minecraft, Level* level, User* user, int dimension, bool isCreative);
    ~LocalPlayer() override;

    void _init();
    void reset() override;

    void tick() override;
    void move(float xa, float ya, float za) override;
    // The host moves this player only to put it somewhere, which it catches up with at once
    void lerpTo(float x, float y, float z, float yRot, float xRot, int steps) override {
        lerpSteps(x, y, z, yRot, xRot, steps);
    }

    // Tells the host the changed items and the held slot, which it must know before an action
    void sendItems();

    void aiStep() override;
    void updateAi() override;

    void setKey(int eventKey, bool eventKeyState);
    void releaseAllKeys();

    void addAdditonalSaveData(CompoundTag& entityTag) override;
    void readAdditionalSaveData(const CompoundTag& entityTag) override;

    void closeContainer() override;

    using Player::drop;
    void drop(ItemInstance* item, bool randomly) override;
    void take(Entity* e, int orgCount) override;

    void startCrafting(int x, int y, int z, int tableSize) override;
    void startStonecutting(int x, int y, int z) override;

    void openContainer(ChestTileEntity* container) override;
    void openFurnace(FurnaceTileEntity* e) override;

    bool isSneaking() override;

    void actuallyHurt(const DamageSource& source, int dmg) override;
    void hurtTo(int newHealth);
    /// The inventory, a chest or a furnace, if one is open
    void closeItems();

    bool isLocalPlayer() const override { return true; }

    void respawn();

    void animateRespawn() override {}
    float getFieldOfViewModifier();
    // Says a line to all players
    void chat(const std::string& message);
    void displayClientMessage(const std::string& messageId) override;

    void awardStat(Stat* stat, int count) {
        //minecraft->stats.award(stat, count);
        //minecraft->achievementPopup.popup("Achievement get!", stat.name);
    }
    void causeFallDamage(float distance) override;

    int startSleepInBed(int x, int y, int z) override;
    void stopSleepInBed(bool forcefulWakeUp, bool updateLevelList, bool saveRespawnPoint) override;

    void swing() override;
    void openTextEdit(TileEntity* tileEntity) override;

private:
    void calculateFlight(float xa, float ya, float za);
    bool isSolidTile(int x, int y, int z);
    void updateSelectedItem();
    void updateArmorTypeHash();

public:
    IMoveInput* input = nullptr;
    InventoryMirror inventoryMirror;
    bool autoJumpEnabled = true; // << best feature ever

protected:
    Minecraft* minecraft;
    int jumpTriggerTime;
    int ascendTriggerTime;
    int descendTriggerTime;
    bool ascending, descending;

private:
    // local player fly
    // -----------------------
    float flyX, flyY, flyZ;

    // smooth camera settings
    SmoothFloat smoothFlyX;
    SmoothFloat smoothFlyY;
    SmoothFloat smoothFlyZ;

    int autoJumpTime;

    int sentInventoryItemId = -1;
    int sentInventoryItemData = -1;
    int sentInventorySlot;

    int armorTypeHash = 0;
};

#endif /*NET_MINECRAFT_CLIENT_PLAYER__LocalPlayer_H__*/
