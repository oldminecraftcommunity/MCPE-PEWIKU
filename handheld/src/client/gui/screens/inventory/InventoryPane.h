#ifndef NET_MINECRAFT_CLIENT_GUI_COMPONENTS__InventoryPane_H__
#define NET_MINECRAFT_CLIENT_GUI_COMPONENTS__InventoryPane_H__

#include "GridLayout.h"
#include "../../components/ScrollingPane.h"

class Minecraft;
class ItemInstance;

class IInventoryPaneCallback;

// A scrolled grid of items
class InventoryPane: public ScrollingPane
{
	typedef ScrollingPane super;
public:
	InventoryPane(IInventoryPaneCallback* screen, Minecraft* mc, const IntRectangle& area, int numItems, int margin = 0);

	void tick();
	void renderBatch(std::vector<GridItem>& items, float alpha) override;
	bool onSelect(int gridId, bool selected) override;

	const IntRectangle rect; // the whole area
	bool alwaysShaded = true; // at the top and at the bottom, also when no cells are hidden there

	// A bar over this item shows how much of it will be moved
	int markerIndex = -1;
	float markerShare = 0;
private:
	typedef std::vector<const ItemInstance*> ItemList;

	void renderCells(const std::vector<GridItem>& cells, const ItemList& items);
	void renderItems(const std::vector<GridItem>& cells, const ItemList& items);
	void renderMarker(const std::vector<GridItem>& cells);
	void renderCounts(const std::vector<GridItem>& cells, const ItemList& items);
	void renderDamage(const std::vector<GridItem>& cells, const ItemList& items);

	IInventoryPaneCallback* screen;
	Minecraft* mc;
	int lastItemIndex = -1;
	int lastItemTicks = -1;
};

class IInventoryPaneCallback
{
public:
	virtual ~IInventoryPaneCallback() {}
	virtual bool addItem(const InventoryPane* forPane, int index) = 0;
	virtual bool isAllowed( int slot ) = 0;
	virtual std::vector<const ItemInstance*> getItems(const InventoryPane* forPane) = 0;
};

#endif /*NET_MINECRAFT_CLIENT_GUI_COMPONENTS__InventoryPane_H__*/
