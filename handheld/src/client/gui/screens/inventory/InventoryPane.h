#pragma once

#include "GridLayout.h"
#include "../../GuiComponent.h"
#include "../../components/DragScroll.h"
#include <string>
#include <vector>

class Font;
class InventoryPane;
class ItemInstance;

// The owner of the items in a grid
class IInventoryPaneCallback
{
public:
    virtual ~IInventoryPaneCallback() = default;
    // The cell was pressed and released. True when the item has moved.
    virtual bool addItem(const InventoryPane* pane, int index) = 0;
    virtual bool isAllowed(int index) = 0;
    virtual void onHold(InventoryPane& pane, int index) {}
    virtual const ItemInstance* getItem(const InventoryPane* pane, int index) = 0;
};

// A scrolled grid of items in a frame
class InventoryPane : public GuiComponent
{
public:
    explicit InventoryPane(IInventoryPaneCallback* owner);

    // Keeps the scroll position, but ends a hold: another item can be under the pointer now
    void setFrame(const IntRectangle& frame);
    void setCount(int count);
    const IntRectangle& getFrame() const { return frame; }
    int getCount() const { return count; }

    void tick();
    void render(Minecraft* minecraft, int xm, int ym);
    void scrollBy(float pixels) { scroll.scrollBy(-pixels); }
    // A click on a cell is for the owner
    void press(float x, float y);
    void release(float x, float y);

    // The cell at a point of the screen, -1 outside the cells
    int getIndexAt(float x, float y) const;
    // The cell that the pointer was over in the last frame, or -1
    int getHoveredIndex() const { return hoveredIndex; }
    int getHeldMs() const;
    GridLayout::CellPosition getCell(int index) const;

    // Says why there is nothing in the frame
    std::string emptyText;

    // A bar over this item shows the share of it that will be moved
    int markerIndex = -1;
    float markerShare = 0;

private:
    struct Cell {
        int index;
        const ItemInstance* item;
        float x, y, iconX, iconY; // on window pixels
        bool isAllowed;
    };
    using Cells = std::vector<Cell>;

    void layout();
    int getContentHeight() const;
    void followPointer(float x, float y);
    Cells getVisibleCells() const;
    void renderCells(Minecraft* minecraft, const Cells& cells);
    void renderIcons(Minecraft* minecraft, const Cells& cells);
    void renderMarker(const Cells& cells);
    void renderCounts(Minecraft* minecraft, const Cells& cells);
    void renderDamage(const Cells& cells);
    void renderEmptyText(Font& font);

    IInventoryPaneCallback* const owner;
    IntRectangle frame, area; // the area is of the cells
    int count = 0, columns = 1;

    DragScroll scroll;
    int hoveredIndex = -1, heldIndex = -1;
    double heldSince = 0;

    // The last moved item is dark for a moment
    int movedIndex = -1, movedTicks = 0;
};
