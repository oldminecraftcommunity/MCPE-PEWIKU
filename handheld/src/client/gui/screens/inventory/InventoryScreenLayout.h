#pragma once

#include "GridLayout.h"
#include "../../hud/HotbarLayout.h"

// A panel above the hotbar with tabs at its side. The tabs go from the bottom up, the close button is at the top.
namespace InventoryScreenLayout {

constexpr int TabSize = 24, TabGap = 2;
constexpr int PanelBorder = 3; // the chosen tab covers it

struct Layout {
    IntRectangle panel, page, close;
    int tabX;
    IntRectangle tab(int index) const {
        return {tabX, panel.bottom() - 1 - TabSize - index * (TabSize + TabGap), TabSize, TabSize};
    }
};

inline Layout calculate(int width, int height, bool tabsOnTheRight) {
    const int screenMargin = 2, panelMargin = 6;
    const int tabsWidth = TabSize - PanelBorder;
    const int pageWidth = GridLayout::fitWidth(width - 2 * screenMargin - tabsWidth - 2 * panelMargin);
    const int panelWidth = pageWidth + 2 * panelMargin;
    const int left = (width - tabsWidth - panelWidth) / 2;

    Layout layout;
    layout.panel = {
        tabsOnTheRight ? left : left + tabsWidth, screenMargin, panelWidth,
        height - HotbarLayout::Height - 1 - screenMargin
    };
    layout.page = layout.panel.inset(panelMargin);
    layout.tabX = tabsOnTheRight ? layout.panel.right() - PanelBorder : left;
    layout.close = {tabsOnTheRight ? layout.panel.right() : left, layout.panel.y, tabsWidth, TabSize - 1};
    return layout;
}

} // namespace InventoryScreenLayout
