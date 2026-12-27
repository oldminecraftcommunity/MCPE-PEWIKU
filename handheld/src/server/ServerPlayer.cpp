#include "ServerPlayer.h"

#include <algorithm>

#include "../network/RakNetInstance.h"
#include "../network/packet/ContainerOpenPacket.h"
#include "../network/packet/ContainerClosePacket.h"
#include "../network/packet/ContainerSetDataPacket.h"
#include "../network/packet/ContainerSetSlotPacket.h"
#include "../network/packet/ContainerSetContentPacket.h"
#include "../network/packet/ChatPacket.h"
#include "../network/packet/EntityEventPacket.h"
#include "../network/packet/SetHealthPacket.h"
#include "../network/packet/SetEntityMotionPacket.h"
#include "../network/packet/TakeItemEntityPacket.h"
#include "../client/Minecraft.h"
#include "../world/level/Level.h"
#include "../world/level/tile/entity/FurnaceTileEntity.h"
#include "../world/inventory/FurnaceMenu.h"
#include "../world/inventory/FillingContainer.h"
#include "../world/inventory/ChestMenu.h"
#include "../world/entity/EntityEvent.h"
#include "../world/entity/player/Inventory.h"
#include "../network/packet/AnimatePacket.h"
#include "../world/level/tile/entity/ChestTileEntity.h"
#include "../network/packet/HurtArmorPacket.h"

ServerPlayer::ServerPlayer(Minecraft* minecraft, Level* level)
    : super(level, level->getLevelData()->getGameType() == GameType::Creative),
      _mc(minecraft),
      _sentHealth(-999),
      _containerCounter(0) {
    hasFakeInventory = true;
    footSize = 0;
}

ServerPlayer::~ServerPlayer() {
    delete containerMenu;
}

void ServerPlayer::stopSleepInBed(bool forcefulWakeUp, bool updateLevelList, bool saveRespawnPoint) {
    if (isSleeping()) {
        AnimatePacket packet(AnimatePacket::WAKE_UP, this);
        _mc->raknetInstance->send(owner, packet);
    }
    super::stopSleepInBed(forcefulWakeUp, updateLevelList, saveRespawnPoint);
}

void ServerPlayer::aiStep() {
    updateAttackAnim();
    super::aiStep();
}

void ServerPlayer::skipOldItems(int pingMs) {
    constexpr int MsPerTick = 1000 / SharedConstants::TicksPerSecond;
    // A ping is -1 until it is measured
    oldItemsTicks = (std::max)(pingMs, 0) / MsPerTick + 2;
}

void ServerPlayer::tick() {
    super::tick();
    if (oldItemsTicks > 0) --oldItemsTicks;

    if (isUsingItem()) {
        ItemInstance* item = inventory->getSelected();
        if (item && item->sameItem(&useItem))
            useItemDuration--;
        else
            stopUsingItem();
    }

    // The guest moves itself and does not know what the tiles do to it
    checkTileCollisions();

    if (containerMenu) containerMenu->broadcastChanges();

    if (health != _sentHealth) {
        _sentHealth = health;
        SetHealthPacket packet(health);
        _mc->raknetInstance->send(owner, packet);
    }
}

// The guest moves its player itself and gets only what the host does to it: one packet, so it must not get lost
void ServerPlayer::onPushed() {
    SetEntityMotionPacket packet(this);
    packet.reliability = RELIABLE;
    _mc->raknetInstance->send(packet);
}

void ServerPlayer::take(Entity* e, int orgCount) {
    TakeItemEntityPacket packet(e->entityId, entityId);
    _mc->raknetInstance->send(packet);

    super::take(e, orgCount);
}

void ServerPlayer::hurtArmor(int dmg) {
    super::hurtArmor(dmg);
    HurtArmorPacket packet(dmg);
    _mc->raknetInstance->send(owner, packet);
}

void ServerPlayer::openContainer(ChestTileEntity* container) {
    LOGV("Client is opening a container\n");
    nextContainerCounter();
    ContainerOpenPacket packet(
        _containerCounter, ContainerType::CONTAINER, container->getContainerSize(), container->x, container->y,
        container->z
    );
    _mc->raknetInstance->send(owner, packet);
    setContainerMenu(new ChestMenu(container));
}

void ServerPlayer::openFurnace(FurnaceTileEntity* furnace) {
    LOGV("Client is opening a furnace\n");
    nextContainerCounter();
    ContainerOpenPacket packet(
        _containerCounter, ContainerType::FURNACE, furnace->getContainerSize(), furnace->x, furnace->y, furnace->z
    );
    _mc->raknetInstance->send(owner, packet);
    setContainerMenu(new FurnaceMenu(furnace));
}

void ServerPlayer::closeContainer() {
    LOGV("Client is closing a container\n");
    ContainerClosePacket packet(containerMenu->containerId);
    _mc->raknetInstance->send(owner, packet);
    doCloseContainer();
}

void ServerPlayer::doCloseContainer() {
    if (!containerMenu) {
        LOGE("Container is missing @ doCloseContainer!\n");
    }
    setContainerMenu(nullptr);
}

//
// IContainerListener
//
void ServerPlayer::setContainerData(BaseContainerMenu* menu, int id, int value) {
    ContainerSetDataPacket p(menu->containerId, id, value);
    _mc->raknetInstance->send(owner, p);
}

void ServerPlayer::slotChanged(BaseContainerMenu* menu, int slot, const ItemInstance& item, bool isResultSlot) {
    if (isResultSlot) return;
    ContainerSetSlotPacket p(menu->containerId, slot, item);
    _mc->raknetInstance->send(owner, p);
}

void ServerPlayer::refreshContainer(BaseContainerMenu* menu, const std::vector<ItemInstance>& items) {
    ContainerSetContentPacket p(menu->containerId, menu->getItems());
    _mc->raknetInstance->send(owner, p);
}

void ServerPlayer::nextContainerCounter() {
    // The other ids are for the inventory and the armor
    if (++_containerCounter >= 100) _containerCounter = 1;
}

void ServerPlayer::setContainerMenu(BaseContainerMenu* menu) {
    if (containerMenu == menu) return;

    if (containerMenu) {
        containerMenu->onClosed();
        delete containerMenu;
    }

    containerMenu = menu;
    if (containerMenu) {
        containerMenu->onOpened();
        containerMenu->containerId = _containerCounter;
        containerMenu->setListener(this);
    }
}

void ServerPlayer::completeUsingItem() {
    EntityEventPacket p(entityId, EntityEvent::USE_ITEM_COMPLETE);
    _mc->raknetInstance->send(owner, p);
    super::completeUsingItem();
}

void ServerPlayer::displayClientMessage(const std::string& messageId) {
    ChatPacket package(messageId);
    _mc->raknetInstance->send(owner, package);
}
