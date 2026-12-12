#pragma once
#include "../../GuiComponent.h"
#include "../../components/InventoryPane.h"
#include <memory>
#include <vector>

class ItemInstance;
class NinePatchLayer;

// What the pointer is over, if it is an item
struct HoveredItem {
	HoveredItem() : item(nullptr), slot(-1) {}
	explicit HoveredItem(const ItemInstance* item, int slot = -1) : item(item), slot(slot) {}

	const ItemInstance* item;
	int slot; // in the inventory of the player, -1 for the other items
};

// The content of one tab of the inventory. Its parts lie in wells: sunken areas with a frame.
class InventoryPage : public GuiComponent {
public:
	explicit InventoryPage(Minecraft* minecraft);
	~InventoryPage();

	virtual void setupPositions(const IntRectangle& area) = 0;
	// Also for a hidden page: the inventory can change behind it
	virtual void tick() = 0;
	virtual void render(int xm, int ym, float a) = 0;
	virtual void scrollBy(float distance) = 0;
	virtual void buttonClicked(Button* button) {}
	virtual HoveredItem getHoveredItem() = 0;

	const std::vector<Button*>& getButtons() const { return buttons; }

	// The width of a well that a grid of items fills, with the same margin on all sides of the cells
	static int fitGrid(int available);
protected:
	static const int Gap = 6; // between the wells

	static IntRectangle getInside(const IntRectangle& well);
	void renderWell(const IntRectangle& well);
	std::unique_ptr<Touch::InventoryPane> createGrid(Touch::IInventoryPaneCallback* callback, const IntRectangle& well, int numItems);

	Minecraft* minecraft;
	std::vector<Button*> buttons; // the page owns and draws them, the screen finds the clicked one
private:
	std::unique_ptr<NinePatchLayer> frame;
};
