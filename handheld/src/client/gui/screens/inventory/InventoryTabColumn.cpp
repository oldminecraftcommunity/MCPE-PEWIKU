#include "InventoryTabColumn.h"
#include "InventoryScreenLayout.h"
#include "InventoryTab.h"
#include "../../components/ScrollDecor.h"

InventoryTabColumn::InventoryTabColumn() {
    gap = InventoryScreenLayout::TabGap;
    rightSpace = 0;
    isFixedWhenFits = true;
}

InventoryTab& InventoryTabColumn::at(int index) const {
    return static_cast<InventoryTab&>(*children[children.size() - 1 - index]);
}

void InventoryTabColumn::add(InventoryTab* tab) {
    tab->height = InventoryScreenLayout::TabSize;
    children.emplace(children.begin(), tab);
}

void InventoryTabColumn::choose(int index) {
    for (int i = 0; i < (int)children.size(); ++i)
        at(i).chosen = i == index;
    scrollTo(at(index));
}

void InventoryTabColumn::place(const IntRectangle& area) {
    const bool wasAtEnd = isAtEnd();
    const int count = (int)children.size();
    const int shown = Mth::Min(area.h, count * InventoryScreenLayout::TabSize + (count - 1) * gap);
    setArea({area.x, area.bottom() - shown, area.w, shown});
    setupPositions();
    if (wasAtEnd) scrollToEnd();
}

void InventoryTabColumn::renderOthers(Minecraft* minecraft, int xm, int ym) {
    renderTabs(minecraft, xm, ym, false);
}

void InventoryTabColumn::renderChosen(Minecraft* minecraft, int xm, int ym) {
    renderTabs(minecraft, xm, ym, true);
}

void InventoryTabColumn::renderTabs(Minecraft* minecraft, int xm, int ym, bool isChosen) {
    isChosenRendered = isChosen;
    render(minecraft, xm, ym);
}

void InventoryTabColumn::renderRows(Minecraft* minecraft, int xm, int ym) {
    for (int i = 0; i < (int)children.size(); ++i)
        if (at(i).chosen == isChosenRendered) at(i).render(minecraft, xm, ym);
}

// The world is seen between the tabs, so only they get darker
void InventoryTabColumn::renderEdges(float hiddenAbove, float hiddenBelow) {
    ScrollDecor decor;
    for (int i = 0; i < (int)children.size(); ++i)
        if (at(i).chosen == isChosenRendered) decor.drawEdges(getArea(), hiddenAbove, hiddenBelow, at(i).getArea());
}
