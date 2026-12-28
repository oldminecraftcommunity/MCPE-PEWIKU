#pragma once

#include "GridLayout.h"

// The armor of the inventory on the left, the worn one in a column, the player on the right. The player gets the
// space that the figure needs, the rest is for the list; each has at least 45 parts of 100.
namespace ArmorPageLayout {

constexpr int Slots = 4, LargestSlot = 28, SlotGap = 5, ColumnMargin = 6;
constexpr float ModelHeight = 2.05f, ModelWidth = 1.3f; // in blocks, with the arms that swing
constexpr float HeldWidth = 1.7f;                       // with a block in the hand, which is nearer to the eye
constexpr int ModelMargin = Frames::Border + 8, HeldMargin = Frames::Border + 3;

struct Layout {
    IntRectangle list, firstSlot, player;
    float modelScale; // points of the interface for one block
    int modelFeetY;
    IntRectangle slot(int index) const {
        return {firstSlot.x, firstSlot.y + (firstSlot.h + SlotGap) * index, firstSlot.w, firstSlot.h};
    }
};

inline Layout calculate(const IntRectangle& page) {
    const int fitting = (page.h - (Slots - 1) * SlotGap) / Slots;
    const int slot = fitting < LargestSlot ? fitting : LargestSlot;
    const int columnHeight = Slots * slot + (Slots - 1) * SlotGap;
    const int space = page.w - slot - 2 * ColumnMargin;

    const float byHeight = (page.h - 2 * ModelMargin) / ModelHeight;
    const int figure = (int)(byHeight * ModelWidth) + 1 + 2 * ModelMargin;
    // The figure is thin on a low screen and too wide for a narrow one
    const int least = space * 45 / 100, most = space * 55 / 100;
    const int listSpace = space - figure < least ? least : space - figure < most ? space - figure : most;

    Layout layout;
    layout.list = {page.x, page.y, GridLayout::fitWidth(listSpace), page.h};
    layout.firstSlot = {layout.list.right() + ColumnMargin, page.y + (page.h - columnHeight) / 2, slot, slot};
    const int playerX = layout.firstSlot.right() + ColumnMargin;
    layout.player = {playerX, page.y, page.right() - playerX, page.h};

    const IntRectangle inside = layout.player.inset(ModelMargin);
    const float byWidth = (layout.player.w - 2 * HeldMargin) / HeldWidth;
    layout.modelScale = byHeight < byWidth ? byHeight : byWidth;
    layout.modelFeetY = inside.y + (int)(inside.h + layout.modelScale * ModelHeight) / 2;
    return layout;
}

} // namespace ArmorPageLayout
