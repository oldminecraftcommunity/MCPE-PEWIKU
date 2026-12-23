#pragma once
#include "../../components/buttons/Button.h"
#include "../../../../world/item/ItemInstance.h"

// A tab on the side of the inventory panel, with an item as its icon. The chosen one is a part of the panel.
class InventoryTab : public Button
{
public:
    InventoryTab(const ItemInstance& icon, bool isOnTheRight);

protected:
    void renderBackground(Minecraft* minecraft, ControlState state) override;
    void renderFace(Minecraft* minecraft, ControlState state) override;

private:
    bool isPressed(ControlState state) const;

    const ItemInstance icon;
    const bool isOnTheRight;
};
