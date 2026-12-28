#pragma once

#include "../../components/ScrollList.h"
#include <functional>

class InventoryTab;
class ItemInstance;

// The tabs at the side of the panel, from the bottom up. What does not fit is over the upper end.
class InventoryTabColumn : public ScrollList
{
public:
    InventoryTabColumn();

    void add(InventoryTab* tab);
    void choose(int index);
    // The tabs stand at the bottom of the area
    void place(const IntRectangle& area);

    // The panel covers the edge of the other tabs, the chosen one covers the edge of the panel
    void renderOthers(Minecraft* minecraft, int xm, int ym);
    void renderChosen(Minecraft* minecraft, int xm, int ym);

protected:
    void renderRows(Minecraft* minecraft, int xm, int ym) override;
    void renderEdges(float hiddenAbove, float hiddenBelow) override;
    void renderBar(float hiddenAbove, float brightness) override {}

private:
    InventoryTab& at(int index) const;

    void renderTabs(Minecraft* minecraft, int xm, int ym, bool isChosen);

    bool isChosenRendered = false;
};
