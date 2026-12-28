#pragma once
#include "../../components/buttons/Button.h"
#include "../../style/Icons.h"
#include "../../../../world/item/ItemInstance.h"

// A tab on the side of the inventory panel. The chosen one is a part of the panel.
class InventoryTab : public Button
{
public:
    explicit InventoryTab(bool isOnTheRight) : isOnTheRight(isOnTheRight) {}

protected:
    void renderBackground(Minecraft* minecraft, ControlState state) override;

    bool isPressed(ControlState state) const;
    bool isBright(ControlState state) const;

private:
    const bool isOnTheRight;
};

// Opens a page, with an item as its icon
class PageTab : public InventoryTab
{
public:
    PageTab(const ItemInstance& icon, bool isOnTheRight) : InventoryTab(isOnTheRight), icon(icon) {}

protected:
    void renderFace(Minecraft* minecraft, ControlState state) override;

private:
    const ItemInstance icon;
};

// Does something at once and is never chosen
class ActionTab : public InventoryTab
{
public:
    ActionTab(const Icon& icon, bool isOnTheRight) : InventoryTab(isOnTheRight), icon(icon) {}

protected:
    void renderFace(Minecraft* minecraft, ControlState state) override;

private:
    const Icon icon;
};
