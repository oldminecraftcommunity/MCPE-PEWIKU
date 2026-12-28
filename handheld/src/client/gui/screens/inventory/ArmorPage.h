#pragma once
#include "ArmorPageLayout.h"
#include "InventoryPage.h"
#include "InventoryPane.h"
#include "PlayerFigure.h"
#include "../../components/buttons/Button.h"

// The armor of the player: what is in the inventory, what is worn, and how it looks
class ArmorPage : public InventoryPage, private IInventoryPaneCallback
{
public:
    explicit ArmorPage(Minecraft* minecraft);

    void setupPositions(const IntRectangle& area) override;
    void tick() override;
    void render(int xm, int ym, float a) override;
    InventoryPane* getGrid() override { return &pane; }
    HoveredItem getHoveredItem() override;

private:
    bool addItem(const InventoryPane* pane, int index) override;
    bool isAllowed(int index) override;
    const ItemInstance* getItem(const InventoryPane* pane, int index) override;

    std::vector<int> findArmor() const;
    void takeOff(int bodySlot);
    void renderWornItem(int bodySlot);

    std::vector<int> slots; // with armor, one for each cell
    InventoryPane pane;
    ArmorPageLayout::Layout layout;
    PlayerFigure figure;
    Button bodyButtons[ArmorPageLayout::Slots];
};
