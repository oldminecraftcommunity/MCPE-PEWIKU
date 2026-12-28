#include "PageList.h"
#include "ScrollDecor.h"
#include "rows/FoldingGroup.h"
#include "../style/Colors.h"

PageList::PageList() {
    endSpace = PageLayout::EndSpace;
}

void PageList::place(const PageLayout::Layout& page) {
    darkened = page.list;
    setArea(page.list);
    leftSpace = page.rowsX - page.list.x;
    rightSpace = page.list.right() - page.rowsX - page.rowsWidth;
    setupPositions();
}

void PageList::placeForTyping(const PageLayout::Layout& page, int visibleHeight, const GuiControl& field) {
    PageLayout::Layout visible = page;
    visible.list.h = visibleHeight - page.list.y;
    place(visible);
    darkened = page.list;
    for (const auto& row : children)
        if (row->visible && row->owns(field)) scrollTo(*row);
}

FoldingGroup& PageList::addGroup(FoldingGroup* group) {
    group->onToggle = [this, group] {
        for (const auto& row : children) {
            auto* other = dynamic_cast<FoldingGroup*>(row.get());
            if (other && other != group) other->setOpen(false);
        }
        setupPositions();
        if (group->isOpen()) scrollTo(*group);
        if (onFold) onFold();
    };
    return addChild(group);
}

void PageList::render(Minecraft* minecraft, int xm, int ym) {
    fill(darkened, Colors::ListShade);
    ScrollList::render(minecraft, xm, ym);
}

void PageList::renderEdges(float hiddenAbove, float hiddenBelow) {
    ScrollDecor().drawPageEdges(getArea(), hiddenAbove, hiddenBelow);
}

void PageList::renderBar(float hiddenAbove, float) {
    ScrollDecor().drawPageBar(getArea(), getContentHeight(), hiddenAbove);
}
