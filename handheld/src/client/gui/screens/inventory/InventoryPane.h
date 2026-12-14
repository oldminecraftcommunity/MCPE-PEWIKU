#pragma once

#include "GridLayout.h"
#include "../../GuiComponent.h"
#include "../../components/DragScroll.h"
#include <vector>

class InventoryPane;
class ItemInstance;

// The owner of the items in a grid
class IInventoryPaneCallback {
public:
	virtual ~IInventoryPaneCallback() {}
	// The cell was pressed and released. True when the item has moved.
	virtual bool addItem(const InventoryPane* pane, int index) = 0;
	virtual bool isAllowed(int index) = 0;
	virtual std::vector<const ItemInstance*> getItems(const InventoryPane* pane) = 0;
};

// A scrolled grid of items in a frame
class InventoryPane : public GuiComponent {
public:
	InventoryPane(IInventoryPaneCallback* owner, Minecraft* minecraft, const IntRectangle& frame, int count);

	void tick();
	void render(int xm, int ym);
	void scrollBy(float pixels) { scroll.scrollBy(-pixels); }

	// The cell at a point of the screen, -1 outside the cells
	int getIndexAt(int x, int y) const;
	// The cell that the pointer was over in the last frame, or -1
	int getHoveredIndex() const { return hoveredIndex; }
	// The cell that has been held since a press on it, or -1
	int getHeldIndex() const { return heldIndex; }
	int getHeldMs() const;
	IntRectangle getCell(int index) const;

	const IntRectangle frame;

	// A bar over this item shows how much of it will be moved
	int markerIndex = -1;
	float markerShare = 0;

private:
	struct Cell {
		int index;
		const ItemInstance* item;
		float x, y, iconX, iconY; // on window pixels
		bool isAllowed;
	};
	typedef std::vector<Cell> Cells;

	void followPointer();
	Cells getVisibleCells() const;
	void renderCells(const Cells& cells);
	void renderIcons(const Cells& cells);
	void renderMarker(const Cells& cells);
	void renderCounts(const Cells& cells);
	void renderDamage(const Cells& cells);

	IInventoryPaneCallback* const owner;
	Minecraft* const minecraft;
	const int count, columns;
	const IntRectangle area; // of the cells

	DragScroll scroll;
	bool wasDown = true; // a press from before the grid does not count
	int hoveredIndex = -1, heldIndex = -1;
	int64_t heldSince = 0;

	// The last moved item is dark for a moment
	int movedIndex = -1, movedTicks = 0;
};
