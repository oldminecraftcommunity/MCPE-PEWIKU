#pragma once

#include "GridLayout.h"

// The armor of the inventory on the left, the worn one in a column, the player on the right
namespace ArmorPageLayout {

constexpr int SlotSize = 20, Slots = 4;

struct Layout {
    IntRectangle list, firstSlot, player;
    float modelScale; // pixels of the interface for one block
    int modelFeetY;
    IntRectangle slot(int index) const { return {firstSlot.x, firstSlot.y + 24 * index, SlotSize, SlotSize}; }
};

inline Layout calculate(const IntRectangle& page, int gap) {
    const int column = SlotSize + 2 * gap;
    const int columnHeight = 24 * (Slots - 1) + SlotSize;
    const float modelHeight = 2.05f, modelWidth = 1.3f; // in blocks, with the arms that swing
    const int modelMargin = Frames::Border + 8;

    Layout layout;
    layout.list = {page.x, page.y, GridLayout::fitWidth((page.w - column) / 2), page.h};
    layout.firstSlot = {layout.list.right() + gap, page.y + (page.h - columnHeight) / 2, SlotSize, SlotSize};
    const int playerX = layout.firstSlot.right() + gap;
    layout.player = {playerX, page.y, page.right() - playerX, page.h};

    const IntRectangle space = layout.player.inset(modelMargin);
    const float byHeight = space.h / modelHeight, byWidth = space.w / modelWidth;
    layout.modelScale = byHeight < byWidth ? byHeight : byWidth;
    layout.modelFeetY = space.y + (int)(space.h + layout.modelScale * modelHeight) / 2;
    return layout;
}

} // namespace ArmorPageLayout
