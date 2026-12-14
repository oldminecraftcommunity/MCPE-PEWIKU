#pragma once
#include "InventoryPage.h"
#include "InventoryPane.h"

// A grid with items of the player. A click puts the item into the selected slot of the hotbar.
class ItemsPage : public InventoryPage, private IInventoryPaneCallback {
public:
	ItemsPage(Minecraft* minecraft, const std::vector<int>& slots);

	void setupPositions(const IntRectangle& area) override;
	void tick() override;
	void render(int xm, int ym, float a) override;
	void scrollBy(float distance) override;
	HoveredItem getHoveredItem() override;
private:
	bool addItem(const InventoryPane* pane, int index) override;
	bool isAllowed(int index) override;
	std::vector<const ItemInstance*> getItems(const InventoryPane* pane) override;

	const std::vector<int> slots; // of the inventory, one for each cell
	std::unique_ptr<InventoryPane> pane;
};
