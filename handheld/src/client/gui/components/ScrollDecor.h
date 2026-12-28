#pragma once

#include "ScrollListLayout.h"
#include "../GuiComponent.h"

// How a scrolled area shows that there is more than fits in it
class ScrollDecor : public GuiComponent
{
public:
    // The edges get darker where something is hidden behind them, the heights say how much
    void drawEdges(const IntRectangle& area, float hiddenAbove, float hiddenBelow);
    // Only on a part of the area, for rows that stand over the world
    void drawEdges(const IntRectangle& area, float hiddenAbove, float hiddenBelow, const IntRectangle& part);
    // The bar is bright while the area is scrolled
    void drawBar(int right, int top, int height, int contentHeight, float hiddenAbove, float brightness);

    // The same for a list without a frame on the whole page: the shade is deeper, the bar is always bright
    void drawPageEdges(const IntRectangle& area, float hiddenAbove, float hiddenBelow);
    void drawPageBar(const IntRectangle& area, int contentHeight, float hiddenAbove);
    // In a frame: a quiet bar on its track, as bright as the one of a page while the list is scrolled
    void drawFramedBar(int right, int top, int height, int contentHeight, float hiddenAbove, float brightness);
    // Of the open chat: a bar alone, the way for it is shorter than the area of the messages
    void drawChatBar(const IntRectangle& way, int areaHeight, int contentHeight, float hiddenAbove);

private:
    // The shade is deepest at the edge
    void drawEdge(const IntRectangle& part, int edge, int end, float hiddenHeight);
    void
    drawTrackedBar(const IntRectangle& track, const ScrollListLayout::Bar& bar, int areaTop, int trackColor, int color);
};
