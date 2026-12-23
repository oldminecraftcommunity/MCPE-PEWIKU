#pragma once
#include "../../GuiComponent.h"
#include <memory>
#include <vector>

class Button;
class InventoryPane;
class ItemInstance;
class ScrollList;

// What the pointer is over, if it is an item
struct HoveredItem {
    HoveredItem() : item(nullptr), slot(-1) {}
    explicit HoveredItem(const ItemInstance* item, int slot = -1) : item(item), slot(slot) {}

    const ItemInstance* item;
    int slot; // in the inventory of the player, -1 for the other items
};

// The content of one tab of the inventory
class InventoryPage : public GuiComponent
{
public:
    explicit InventoryPage(Minecraft* minecraft);
    ~InventoryPage() override = default;

    virtual void setupPositions(const IntRectangle& area) = 0;
    // Once when the page opens, then only while it is shown
    virtual void tick() = 0;
    virtual void render(int xm, int ym, float a) = 0;
    // What the pointer can scroll, a list of rows or a grid of items
    virtual ScrollList* getList() { return nullptr; }
    virtual InventoryPane* getGrid() { return nullptr; }
    virtual HoveredItem getHoveredItem() = 0;

    const std::vector<Button*>& getButtons() const { return buttons; }

protected:
    static constexpr int Gap = 6; // between the parts

    Minecraft* minecraft;
    std::vector<Button*> buttons; // the page owns and draws them, the screen finds the clicked one
};
