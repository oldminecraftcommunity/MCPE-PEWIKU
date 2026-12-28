#pragma once

#include "ScrollList.h"
#include "PageLayout.h"
#include <functional>

class FoldingGroup;

// The list of a page: it takes the whole darkened area, its rows stand in a column with the bar at the edge
class PageList : public ScrollList
{
public:
    PageList();

    void place(const PageLayout::Layout& page);
    /// The rows end above the keyboard of a phone and the one that is typed into comes there. place() ends it.
    /// @param visibleHeight Of the screen above the keyboard
    void placeForTyping(const PageLayout::Layout& page, int visibleHeight, const GuiControl& field);

    /// One group of the list is open at a time. It comes into view
    FoldingGroup& addGroup(FoldingGroup* group);
    // After a group has opened or closed: other controls can be reached now
    std::function<void()> onFold;

    void render(Minecraft* minecraft, int xm, int ym) override;

protected:
    void renderEdges(float hiddenAbove, float hiddenBelow) override;
    void renderBar(float hiddenAbove, float brightness) override;

private:
    IntRectangle darkened;
};
