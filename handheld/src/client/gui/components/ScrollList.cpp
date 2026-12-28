#include "ScrollList.h"
#include "ScrollDecor.h"
#include "../Gui.h"
#include "../../Minecraft.h"
#include "../../../platform/time.h"

void ScrollList::setupPositions() {
    measureRows(isFramed ? width : width - leftSpace - rightSpace);
    if (isFramed && contentHeight > height) measureRows(width - ScrollListLayout::BarSpace);
    scroll.resize(height, contentHeight);
    placeRows();
}

void ScrollList::measureRows(int rowWidth) {
    contentHeight = 2 * endSpace - gap;
    for (auto& child : children) {
        if (!child->visible) continue;
        child->width = rowWidth;
        child->setupPositions();
        contentHeight += child->height + gap;
    }
}

void ScrollList::placeRows() {
    placed = ScrollListLayout::rows(scroll.getOffset(), Gui::scale);
    int top = y + endSpace - placed.whole;
    for (auto& child : children) {
        if (!child->visible) continue;
        child->x = isFramed ? x : x + leftSpace;
        child->y = top;
        child->setupPositions();
        top += child->height + gap;
    }
}

GuiControl* ScrollList::rowControlAt(int px, float py) {
    if (!pointInside(px, Mth::floor(py))) return nullptr;
    return GuiElementContainer::controlAt(px, placed.localY(py, Gui::scale));
}

void ScrollList::scrollTo(const GuiElement& element) {
    scrollBy(ScrollListLayout::reveal(y, height, element.y, element.height));
}

void ScrollList::scrollBy(int pixels) {
    if (pixels == 0 || !scroll.canScroll()) return;
    scroll.scrollBy(-(float)pixels);
    placeRows();
}

void ScrollList::scrollToEnd() {
    scroll.moveToEnd();
    placeRows();
}

void ScrollList::tick(Minecraft* minecraft) {
    scroll.tick();
    GuiElementContainer::tick(minecraft);
}

bool ScrollList::press(int px, float py, double timeMs) {
    if (isFixedWhenFits && !scroll.canScroll()) return false;
    return pointInside(px, Mth::floor(py)) && scroll.press(py, timeMs);
}

bool ScrollList::release(float py) {
    return scroll.release(py, getTimeS() * 1000);
}

void ScrollList::render(Minecraft* minecraft, int xm, int ym) {
    if (width <= 0 || height <= 0) return;
    const float pointerY = minecraft->gui.pointerY();
    scroll.update(pointerY, getTimeS() * 1000);
    const auto offset = ScrollListLayout::rows(scroll.getOffset(), Gui::scale);
    if (offset.whole != placed.whole)
        placeRows();
    else
        placed = offset;

    glEnable2(GL_SCISSOR_TEST);
    minecraft->gui.setScissorRect(getArea());
    glPushMatrix2();
    glTranslatef2(0.f, placed.shift, 0.f);
    renderRows(minecraft, xm, placed.localY(pointerY, Gui::scale));
    glPopMatrix2();
    glDisable2(GL_SCISSOR_TEST);

    renderEdges(scroll.getOffset(), contentHeight - height - scroll.getOffset());
    if (scroll.canScroll()) renderBar(scroll.getOffset(), scroll.getBrightness());
}

void ScrollList::renderRows(Minecraft* minecraft, int xm, int ym) {
    for (auto& child : children) {
        const float top = child->y + placed.shift;
        if (child->visible && top < y + height && top + child->height > y) child->render(minecraft, xm, ym);
    }
}

void ScrollList::renderEdges(float hiddenAbove, float hiddenBelow) {
    if (hasShadedEdges) ScrollDecor().drawEdges(getArea(), hiddenAbove, hiddenBelow);
}

void ScrollList::renderBar(float hiddenAbove, float brightness) {
    ScrollDecor decor;
    if (isFramed)
        decor.drawFramedBar(x + width - ScrollListLayout::BarMargin, y, height, contentHeight, hiddenAbove, brightness);
    else
        decor.drawBar(x + width, y, height, contentHeight, hiddenAbove, brightness);
}
