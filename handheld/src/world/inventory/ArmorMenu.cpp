#include "ArmorMenu.h"
#include "../Container.h"
#include "../entity/player/Player.h"

ArmorMenu::ArmorMenu(Player& player) : super(ContainerType::INVENTORY), player(player) {
    containerId = CONTAINER_ID;
}

ArmorMenu::ItemList ArmorMenu::getItems() {
    ItemList out;
    for (int i = 0; i < Player::NUM_ARMOR; ++i) {
        const ItemInstance* item = player.getArmor(i);
        out.push_back(item ? *item : ItemInstance());
    }
    return out;
}

void ArmorMenu::setSlot(int slot, ItemInstance* item) {
    if (slot < 0 || slot >= Player::NUM_ARMOR) return;
    player.setArmor(slot, ItemInstance::isArmorItem(item) ? item : nullptr);
}
