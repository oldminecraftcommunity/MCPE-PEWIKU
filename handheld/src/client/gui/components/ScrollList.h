#pragma once

#include "DragScroll.h"
#include "ScrollListLayout.h"
#include "GuiElementContainer.h"

// A column of rows that scrolls when it is higher than the area. A row keeps its height and gets the width without
// the place of the scroll bar.
class ScrollList : public GuiElementContainer
{
public:
    void setupPositions() override;
    void tick(Minecraft* minecraft) override;
    void render(Minecraft* minecraft, int xm, int ym) override;
    GuiControl* controlAt(int x, int y) override { return rowControlAt(x, (float)y); }
    GuiControl* rowControlAt(int x, float y);

    void scrollToStart() { scroll = DragScroll(); }
    void scrollTo(const GuiElement& element);
    void scrollBy(int pixels);
    // The pointer can move the rows until the release, which tells whether it has. True when the press has stopped
    // flying rows.
    bool press(int x, float y, double timeMs);
    bool release(float y);
    bool isDragged() const { return scroll.isDragged(); }

    int gap = 0;                                                // between the rows
    int endSpace = 0;                                           // above the first row and under the last one
    int leftSpace = 0, rightSpace = ScrollListLayout::BarSpace; // next to the rows, for a list without a frame
    bool hasShadedEdges = false;
    bool isFramed = false; // the rows also take the place of the bar while there is nothing to scroll

protected:
    // What shows that there is more than fits, over the rows
    virtual void renderDecor(float hiddenAbove, float hiddenBelow, float brightness);

private:
    void measureRows(int rowWidth);
    void placeRows();

    DragScroll scroll;
    int contentHeight = 0;
    ScrollListLayout::RowOffset placed = {};
};
