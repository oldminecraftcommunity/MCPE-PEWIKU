#pragma once

#include "ScrollList.h"
#include "../style/Icons.h"
#include <functional>

class CategoryButton;

// The categories next to a list, signs only: the header names the chosen one. That one is a tab, through which the
// ground of the list is seen. The area is as wide as PageLayout::ColumnWidth. What does not fit is under its end.
class CategoryColumn : public ScrollList
{
public:
    CategoryColumn();

    void add(const Icon& icon, const std::function<void()>& onClick);
    void choose(int index);
    int getChosen() const { return chosen; }
    // Nothing for 0
    void setBadge(int index, int number);

    void setupPositions() override;

protected:
    void renderRows(Minecraft* minecraft, int xm, int ym) override;
    void renderEdges(float hiddenAbove, float hiddenBelow) override;
    void renderBar(float hiddenAbove, float brightness) override {}

private:
    CategoryButton& at(int index) const;

    int chosen = 0;
};
