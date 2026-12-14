#pragma once
#include "ContainerScreen.h"
#include "../../components/HeaderBar.h"
#include "../../../../world/item/ItemInstance.h"

class FurnaceTileEntity;
class Player;

// Things to smelt and to burn on the left, the furnace on the right. Items go to the chosen slot of the furnace.
class FurnaceScreen : public ContainerScreen {
	typedef ContainerScreen super;
public:
	FurnaceScreen(Player* player, FurnaceTileEntity* furnace);
	~FurnaceScreen();

	void init() override;
	void setupPositions() override;
	void tick() override;
protected:
	void buttonClicked(Button* button) override;
	void mouseClicked(int x, int y, int buttonNum) override;
private:
	std::vector<InventoryPane*> getPanes() override;
	bool moveItem(const InventoryPane* pane, int index, int count) override;
	bool isAllowed(int index) override;
	std::vector<const ItemInstance*> getItems(const InventoryPane* pane) override;
	const ItemInstance* getHoveredItem() override;
	void renderContent() override;

	std::vector<int> findUsableItems() const;
	void createPane();
	void takeOut(int slot);
	void sendSlot(int slot);
	// What is in the result slot or will be there
	ItemInstance getResult() const;
	void renderSlot(const BlankButton& button);
	void renderProgress();

	static const int SlotCount = 3;

	Player* player;
	FurnaceTileEntity* furnace;
	// A guest gets a furnace only for the screen
	std::unique_ptr<FurnaceTileEntity> ownFurnace;
	HeaderBar header;
	BlankButton slotButtons[SlotCount];
	BlankButton &ingredient, &fuel, &result;
	int chosenSlot;

	std::vector<int> inventorySlots; // one for each cell
	std::unique_ptr<InventoryPane> pane;
	std::unique_ptr<NinePatchLayer> slotBackground, chosenSlotFrame;
};
