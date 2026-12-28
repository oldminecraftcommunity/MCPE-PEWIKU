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
    // Alone it says that there is nothing to scroll
    void drawTrack(const IntRectangle& track);
    // The bar is bright while the area is scrolled
    /// @param brightness From 0 at rest to 1
    void drawBar(const IntRectangle& track, int areaHeight, int contentHeight, float hiddenAbove, float brightness);

private:
    // The shade is deepest at the edge
    /// @param step 1 when it goes down from the edge, -1 when it goes up
    void drawEdge(const IntRectangle& part, int edge, int step, float hiddenHeight);
};
