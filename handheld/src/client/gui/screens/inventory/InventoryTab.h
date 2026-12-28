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
    void renderFace(Minecraft* minecraft, ControlState state) final;

    // Smaller while the tab is pressed, bright when it is chosen or under the pointer
    virtual void renderIcon(Minecraft* minecraft, float left, float top, float size, bool isBright) = 0;

private:
    bool isPressed(ControlState state) const;

    const bool isOnTheRight;
};

// Opens a page, with an item as its icon
class PageTab : public InventoryTab
{
public:
    PageTab(const ItemInstance& icon, bool isOnTheRight) : InventoryTab(isOnTheRight), icon(icon) {}

protected:
    void renderIcon(Minecraft* minecraft, float left, float top, float size, bool isBright) override;

private:
    const ItemInstance icon;
};

// Does something at once and is never chosen
class ActionTab : public InventoryTab
{
public:
    ActionTab(const Icon& icon, bool isOnTheRight) : InventoryTab(isOnTheRight), icon(icon) {}

protected:
    void renderIcon(Minecraft* minecraft, float left, float top, float size, bool isBright) override;

private:
    const Icon icon;
};
