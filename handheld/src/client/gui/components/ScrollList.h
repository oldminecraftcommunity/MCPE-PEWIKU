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
    void render(Minecraft* minecraft, int xm, int ym) override;
    GuiControl* controlAt(int x, int y) override { return rowControlAt(x, (float)y); }
    GuiControl* rowControlAt(int x, float y);

    void scrollToStart() { scroll = DragScroll(); }
    void scrollToEnd();
    bool isAtEnd() const { return scroll.isAtEnd(); }
    bool canScroll() const { return scroll.canScroll(); }
    void scrollTo(const GuiElement& element);
    void scrollBy(int pixels);
    // The pointer can move the rows until the release, which tells whether it has. True when the press has stopped
    // flying rows.
    bool press(int x, float y, double timeMs);
    bool release(float y);
    bool isDragged() const { return scroll.isDragged(); }

    int columns = 1; // rows of the same height stand beside each other, from left to right
    int gap = 0;                                                // between the rows
    int endSpace = 0;                                           // above the first row and under the last one
    int leftSpace = 0, rightSpace = ScrollListLayout::BarSpace; // next to the rows, for a list without a frame
    int barMargin = ScrollListLayout::BarMargin;
    bool isFramed = false; // the rows also take the place of the bar while there is nothing to scroll
    bool hasEmptyTrack = false;   // the rows leave this place free, and the track stays in it
    bool isFixedWhenFits = false; // else the rows give way to the pointer and come back

protected:
    // Only those that are seen
    virtual void renderRows(Minecraft* minecraft, int xm, int ym);
    // Over the rows. The edges can hide rows that fit, too: while these are pulled over an end
    virtual void renderEdges(float hiddenAbove, float hiddenBelow);
    virtual void renderBar(float hiddenAbove, float brightness);

private:
    void measureRows(int rowWidth);
    void placeRows();

    DragScroll scroll;
    int contentHeight = 0;
    ScrollListLayout::RowOffset placed = {};
};
