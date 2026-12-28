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
    int index = 0;
    for (auto& child : children) {
        if (!child->visible) continue;
        child->width = rowWidth / columns;
        child->setupPositions();
        if (index++ % columns == 0) contentHeight += child->height + gap;
    }
}

void ScrollList::placeRows() {
    placed = ScrollListLayout::rows(scroll.getOffset(), Gui::scale);
    const int left = isFramed ? x : x + leftSpace;
    int top = y + endSpace - placed.whole, index = 0;
    for (auto& child : children) {
        if (!child->visible) continue;
        child->x = left + index % columns * child->width;
        child->y = top;
        child->setupPositions();
        if (++index % columns == 0) top += child->height + gap;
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
    if (scroll.canScroll())
        renderBar(scroll.getOffset(), scroll.getBrightness());
    else if (hasEmptyTrack)
        ScrollDecor().drawTrack(ScrollListLayout::barTrack(getArea(), barMargin));
}

void ScrollList::renderRows(Minecraft* minecraft, int xm, int ym) {
    for (auto& child : children) {
        const float top = child->y + placed.shift;
        if (child->visible && top < y + height && top + child->height > y) child->render(minecraft, xm, ym);
    }
}

void ScrollList::renderEdges(float hiddenAbove, float hiddenBelow) {
    ScrollDecor().drawEdges(getArea(), hiddenAbove, hiddenBelow);
}

void ScrollList::renderBar(float hiddenAbove, float brightness) {
    const IntRectangle track = ScrollListLayout::barTrack(getArea(), barMargin);
    ScrollDecor().drawBar(track, height, contentHeight, hiddenAbove, brightness);
}
