#ifndef NET_MINECRAFT_WORLD_ENTITY_PLAYER__Player_H__
#define NET_MINECRAFT_WORLD_ENTITY_PLAYER__Player_H__

//package net.minecraft.world.entity.player;

#include "Abilities.h"
#include "../Mob.h"
#include "../../Pos.h"
#include "../../food/SimpleFoodData.h"
#include "../../inventory/ArmorMenu.h"
#include "../../inventory/InventoryMenu.h"
#include "../../item/crafting/Recipe.h"
#include "../../level/LevelSettings.h"

class Tile;
class ItemEntity;
class ItemInstance;
class Inventory;
class FillingContainer;
class FurnaceTileEntity;
class CompoundTag;
class ChestTileEntity;
class BaseContainerMenu;
class TileEntity;
class BedSleepingResult
{
public:
    static constexpr int OK = 0;
    static constexpr int NOT_POSSIBLE_HERE = 1;
    static constexpr int NOT_POSSIBLE_NOW = 2;
    static constexpr int TOO_FAR_AWAY = 3;
    static constexpr int OTHER_PROBLEM = 4;
    static constexpr int NOT_SAFE = 5;
};

class Player : public Mob
{
    using super = Mob;
    using PlayerFlagIDType = SynchedEntityData::TypeChar;

    static constexpr int DATA_PLAYER_FLAGS_ID = 16;
    static constexpr int DATA_BED_POSITION_ID = 17;
    static constexpr int PLAYER_SLEEP_FLAG = 1;

public:
    static constexpr int MAX_NAME_LENGTH = 16;
    static constexpr int MAX_HEALTH = 20;
    static constexpr float DEFAULT_WALK_SPEED = 0.1f;
    static constexpr float DEFAULT_FLY_SPEED = 0.02f;
    static constexpr int SLEEP_DURATION = 100;
    static constexpr int WAKE_UP_DURATION = 10;

    Player(Level* level, bool isCreative);
    ~Player() override;

    void _init();
    void reset() override;

    static bool isPlayer(Entity* e);
    static Player* asPlayer(Entity* e);

    void tick() override;
    void aiStep() override;
    void travel(float xa, float ya) override;

    float getWalkingSpeedModifier() override;

    void die(Entity* source) override;
    void remove() override;
    void respawn();
    void resetPos(bool clearMore) override;
    // Moves to the nearest free place around if another player is here or right below. Stays if there is none.
    void stepAsideFrom(const std::vector<Player*>& others);
    Pos getRespawnPosition();
    void setRespawnPosition(const Pos& respawnPosition);

    /// The mode that this player should have, GameType
    int getGameType() const;
    /// Plays creative right now
    bool isCreative() const { return abilities.instabuild; }
    /// The survival items stay aside while the player is creative
    void setCreative(bool isCreative);
    /// Takes away everything, the items that are kept aside too
    void clearItems();

    bool isShootable() override;
    bool isCreativeModeAllowed() override;
    bool isPlayer() override;
    // The player of this game
    virtual bool isLocalPlayer() const { return false; }
    bool isInWall() override;

    virtual bool hasResource(int id);

    bool isUsingItem();
    ItemInstance* getUseItem();

    void startUsingItem(ItemInstance instance, int duration);
    void stopUsingItem();
    void releaseUsingItem();
    virtual void completeUsingItem();

    int getUseItemDuration() override;
    int getTicksUsingItem();

    int getScore();
    void awardKillScore(Entity* victim, int score) override;
    void handleEntityEvent(char id) override;

    virtual void take(Entity* e, int orgCount);
    //void drop();
    using Mob::drop;
    virtual void drop(ItemInstance* item);

    bool canDestroy(Tile* tile);
    float getDestroySpeed(Tile* tile);

    int getMaxHealth() override;
    bool isHurt();

    bool hurt(const DamageSource& source, int dmg) override;
    // Whatever protects the player
    void kill();
    int getArmorTypeHash();

    using Entity::interact;
    void interact(Entity* entity);
    void attack(Entity* entity);
    ItemInstance* getCarriedItem() override;
    bool canUseCarriedItemWhileMoving();

    virtual void startCrafting(int x, int y, int z, int tableSize);
    virtual void startStonecutting(int x, int y, int z);

    virtual void openContainer(ChestTileEntity* container);
    virtual void openFurnace(FurnaceTileEntity* e);
    void tileEntityDestroyed(int tileEntityId);

    virtual void displayClientMessage(const std::string& messageId);
    virtual void animateRespawn();
    float getHeadHeight() override;

    // id == 0 -> not possible to create via serialization (yet)
    int getEntityTypeId() const override { return 0; }

    int getItemInHandIcon(ItemInstance* item, int layer) override;
    bool isSleeping() override;
    virtual int startSleepInBed(int x, int y, int z);
    virtual void stopSleepInBed(bool forcefulWakeUp, bool updateLevelList, bool saveRespawnPoint);
    virtual int getSleepTimer();
    void setAllPlayersSleeping();
    float getSleepRotation();
    bool isSleepingLongEnough();
    ItemInstance* getSelectedItem();
    Inventory* inventory;
    InventoryMenu inventoryMenu;
    ArmorMenu armorMenu;
    // The own inventory or armor or the open container, NULL for another id
    BaseContainerMenu* getMenu(int containerId);
    bool hasRespawnPosition();
    virtual void openTextEdit(TileEntity* tileEntity);

protected:
    bool isImmobile() override;
    void updateAi() override;
    virtual void closeContainer();
    void setDefaultHeadHeight();

    void readAdditionalSaveData(const CompoundTag& entityTag) override;
    void addAdditonalSaveData(CompoundTag& entityTag) override;

    void setBedOffset(int bedDirection);
    bool checkBed();

    static void animateRespawn(Player* player, Level* level);
    void spawnEatParticles(const ItemInstance* useItem, int count);

private:
    void touch(Entity* entity);
    // The rules of the world forbid this damage
    bool isSparedFrom(const DamageSource& source);

    //void eat( ItemInstance* instance );

public:
    char userType = 0;
    int score;
    float oBob, bob;

    std::string name;
    int dimension = 0;

    Abilities abilities;
    SimpleFoodData foodData;
    //Stats stats;

    BaseContainerMenu* containerMenu = nullptr;

    // ok I know it's not so nice to build in RakNet dependency here, BUT I DON'T CARE! MUAHAHAHAHAHAHAHAHAHAHAHAHAHAHAHHAHAHAHAHAHAHAHAHHAHAHAHAHAHAHA
    RakNet::RakNetGUID owner;
    // The game that a guest joined from, 0 if it is not known
    int clientId = 0;
    // Names the file of a guest in the world, 0 when it is not saved
    int characterId = 0;
    // What the host gave to this player alone, Undefined for the mode of the world
    int ownGameType = GameType::Undefined;
    bool hasFakeInventory = false;
    Pos bedPosition;
    float bedOffsetX = 0;
    float bedOffsetY = 0;
    float bedOffsetZ = 0;

protected:
    ItemInstance useItem;
    int useItemDuration = 0;
    short sleepCounter = 0;

private:
    Pos respawnPosition;
    bool playerHasRespawnPosition = false;
    bool playerIsSleeping = false;
    bool allPlayersSleeping = false;

    //FishingHook fishing = NULL;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_PLAYER__Player_H__*/
