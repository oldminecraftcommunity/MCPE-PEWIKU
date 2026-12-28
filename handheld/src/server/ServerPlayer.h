#ifndef ServerPlayer_H__
#define ServerPlayer_H__

#include "../network/GuestFeatures.h"
#include "../network/password/PasswordMark.h"
#include "../world/entity/player/Player.h"
#include "../world/inventory/BaseContainerMenu.h"
#include <optional>

class Minecraft;
class FurnaceTileEntity;
class ItemInstance;
class FillingContainer;
class ChestTileEntity;

class ServerPlayer : public Player, public IContainerListener
{
    using super = Player;

public:
    ServerPlayer(Minecraft* minecraft, Level* level);

    ~ServerPlayer() override;

    void aiStep() override;
    void tick() override;
    void take(Entity* e, int orgCount) override;

    void hurtArmor(int dmg) override;
    bool isMovedHere() const override { return false; }
    void onPushed() override;

    void displayClientMessage(const std::string& messageId) override;

    void openContainer(ChestTileEntity* furnace) override;
    void openFurnace(FurnaceTileEntity* furnace) override;
    void closeContainer() override;
    void doCloseContainer();

    //
    // IContainerListener
    //
    void setContainerData(BaseContainerMenu* menu, int id, int value) override;
    void slotChanged(BaseContainerMenu* menu, int slot, const ItemInstance& item, bool isResultSlot) override;
    void refreshContainer(BaseContainerMenu* menu, const std::vector<ItemInstance>& items) override;

    void stopSleepInBed(bool forcefulWakeUp, bool updateLevelList, bool saveRespawnPoint) override;

    void completeUsingItem() override;

    /// The host has replaced the items: what the guest sends until it knows about that is of the old ones
    void skipOldItems(int pingMs);
    /// Also not from a dead guest, whose items are where the host left them
    bool takesItems() const { return health > 0 && oldItemsTicks == 0; }

    GuestFeatures features;
    // Of the password of operators that the guest has given, see WorldAccess::isOperatorPassword()
    std::optional<PasswordMark::Salt> operatorSalt;

private:
    void nextContainerCounter();
    void setContainerMenu(BaseContainerMenu* menu);

    Minecraft* _mc;
    int _sentHealth;
    // The id of the open container
    int _containerCounter;
    int oldItemsTicks = 0;
};

#endif /*ServerPlayer_H__*/
