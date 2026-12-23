#ifndef NET_MINECRAFT_CLIENT_PLAYER__InventoryMirror_H__
#define NET_MINECRAFT_CLIENT_PLAYER__InventoryMirror_H__

#include <vector>

#include "../../world/inventory/BaseContainerMenu.h"

class IRakNetInstance;
class Player;

// A guest changes its inventory and armor itself. The mirror tells the host about the changes,
// so the copy that the host drops and saves stays the same.
class InventoryMirror : public IContainerListener
{
public:
    InventoryMirror(Player& player, IRakNetInstance& raknetInstance);

    // From now on tells the changes of the inventory or armor. Both sides must have the same items
    void start(BaseContainerMenu& menu);
    void tick();

    void slotChanged(BaseContainerMenu* menu, int slot, const ItemInstance& item, bool isResultSlot) override;

private:
    void sendHotbar();

    Player& player;
    IRakNetInstance& raknetInstance;
    std::vector<int> sentHotbar;
};

#endif /*NET_MINECRAFT_CLIENT_PLAYER__InventoryMirror_H__*/
