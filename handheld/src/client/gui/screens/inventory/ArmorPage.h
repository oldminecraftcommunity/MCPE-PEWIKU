#pragma once
#include "InventoryPage.h"

// The armor of the player: what is in the inventory, what is worn, and how it looks
class ArmorPage : public InventoryPage, private Touch::IInventoryPaneCallback {
public:
	explicit ArmorPage(Minecraft* minecraft);
	~ArmorPage();

	void setupPositions(const IntRectangle& area) override;
	void tick() override;
	void render(int xm, int ym, float a) override;
	void scrollBy(float distance) override;
	void buttonClicked(Button* button) override;
	HoveredItem getHoveredItem() override;
private:
	bool addItem(const Touch::InventoryPane* pane, int index) override;
	bool isAllowed(int index) override;
	std::vector<const ItemInstance*> getItems(const Touch::InventoryPane* pane) override;

	std::vector<int> findArmor() const;
	void takeOff(int bodySlot);
	void renderWornItem(int bodySlot);
	void renderPlayer(float x, float y);

	static const int BodySlots = 4;

	std::vector<int> slots; // with armor, one for each cell
	std::unique_ptr<Touch::InventoryPane> pane;
	IntRectangle listWell, playerWell;
	BlankButton bodyButtons[BodySlots];
	std::unique_ptr<NinePatchLayer> slotFrame;
};
