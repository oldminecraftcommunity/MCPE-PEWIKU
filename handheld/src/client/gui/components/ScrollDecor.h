#pragma once

#include "../GuiComponent.h"

// How a scrolled area shows that there is more than fits in it
class ScrollDecor : public GuiComponent
{
public:
    // The edges get darker where something is hidden behind them, the heights say how much
    void drawEdges(const IntRectangle& area, float hiddenAbove, float hiddenBelow);
    // The bar is bright while the area is scrolled
    void drawBar(int right, int top, int height, int contentHeight, float hiddenAbove, float brightness);
};
