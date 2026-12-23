#pragma once
#include "ContainerScreen.h"
#include "ContainerLayouts.h"
#include "../../../../world/item/ItemInstance.h"

class FurnaceTileEntity;
class Player;

// Things to smelt and to burn on the left, the furnace on the right. Items go to the chosen slot of the furnace.
class FurnaceScreen : public ContainerScreen
{
    using super = ContainerScreen;

public:
    FurnaceScreen(Player* player, FurnaceTileEntity* furnace);
    ~FurnaceScreen() override;

    void init() override;
    void setupPositions() override;
    void tick() override;

protected:
    void mouseClicked(const MouseAction& event) override;

private:
    std::vector<InventoryPane*> getPanes() override;
    bool moveItem(const InventoryPane* pane, int index, int count) override;
    bool isAllowed(int index) override;
    const ItemInstance* getItem(const InventoryPane* pane, int index) override;
    const ItemInstance* getHoveredItem() override;
    void renderContent() override;

    void findItems();
    void takeOut(int slot);
    void sendSlot(int slot);
    // What is in the result slot or will be there
    ItemInstance getResult() const;
    void clickSlot(int slot);
    void renderSlot(int slot);
    void renderLabel(const char* textId, const IntRectangle& slot, int y);
    void renderProgress();

    static constexpr int SlotCount = 3;

    Player* player;
    FurnaceTileEntity* furnace;
    // A guest gets a furnace only for the screen
    std::unique_ptr<FurnaceTileEntity> ownFurnace;
    HeaderBar header;
    Button slotButtons[SlotCount];
    FurnaceScreenLayout::Layout layout;
    int chosenSlot;

    std::vector<int> inventorySlots; // one for each cell
    InventoryPane pane;
};
