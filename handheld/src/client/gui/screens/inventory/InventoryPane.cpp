#include "InventoryPane.h"
#include "../../components/ScrollDecor.h"
#include "../../style/ControlState.h"
#include "../../style/Frames.h"
#include "../../style/Colors.h"
#include "../../style/SmallText.h"
#include "../../Font.h"
#include "../../Gui.h"
#include "../../../Minecraft.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../renderer/Tesselator.h"
#include "../../../renderer/Textures.h"
#include "../../../../platform/time.h"
#include "../../../../util/Mth.h"
#include "../../../../world/item/ItemInstance.h"

using GridLayout::CellSize;

constexpr int TouchMargin = 6;  // a drag can start this far above or below the cells
constexpr float IconOffset = 5; // of a 16x16 icon in a cell
constexpr int MovedTicks = 7;
constexpr float ForbiddenLight = 0.25f; // of the things that cannot be moved

InventoryPane::InventoryPane(IInventoryPaneCallback* owner) : owner(owner) {}

void InventoryPane::setFrame(const IntRectangle& value) {
    frame = value;
    layout();
}

void InventoryPane::setCount(int value) {
    count = value;
    layout();
}

void InventoryPane::layout() {
    area = GridLayout::placeCells(frame);
    columns = Mth::Max(1, area.w / CellSize);
    hoveredIndex = heldIndex = -1;
    scroll.resize(area.h, getContentHeight());
}

int InventoryPane::getContentHeight() const {
    return (count + columns - 1) / columns * CellSize;
}

void InventoryPane::tick() {
    scroll.tick();
    if (movedTicks > 0) --movedTicks;
}

GridLayout::CellPosition InventoryPane::getCell(int index) const {
    return {
        (float)(area.x + index % columns * CellSize),
        Gui::scale.align(area.y - scroll.getOffset()) + index / columns * CellSize
    };
}

int InventoryPane::getIndexAt(float x, float y) const {
    return GridLayout::indexAt(area, columns, count, scroll.getOffset(), Gui::scale, x, y);
}

int InventoryPane::getHeldMs() const {
    return heldIndex < 0 ? 0 : (int)(getTimeS() * 1000 - heldSince);
}

void InventoryPane::press(float x, float y) {
    if (x < area.x || x >= area.right() || y < area.y - TouchMargin || y >= area.bottom() + TouchMargin) return;
    markerShare = 0;
    heldSince = getTimeS() * 1000;
    // A press on flying items only stops them
    heldIndex = scroll.press(y, heldSince) ? -1 : getIndexAt(x, y);
}

void InventoryPane::release(float x, float y) {
    const bool wasDragged = scroll.release(y, getTimeS() * 1000);
    const int index = !wasDragged && getIndexAt(x, y) == heldIndex ? heldIndex : -1;
    heldIndex = -1;
    if (index >= 0 && owner->isAllowed(index) && owner->addItem(this, index)) {
        movedIndex = index;
        movedTicks = MovedTicks;
    }
}

void InventoryPane::followPointer(float x, float y) {
    scroll.update(y, getTimeS() * 1000);
    hoveredIndex = scroll.isDragged() ? -1 : getIndexAt(x, y);
    // A drag or another cell under the pointer ends the hold
    if (hoveredIndex != heldIndex) heldIndex = -1;
    markerIndex = -1;
    markerShare = 0;
    if (heldIndex >= 0 && owner->isAllowed(heldIndex)) owner->onHold(*this, heldIndex);
}

InventoryPane::Cells InventoryPane::getVisibleCells() const {
    Cells cells;
    for (int index = 0; index < count; ++index) {
        const auto position = getCell(index);
        const float x = position.x, y = position.y;
        if (y + CellSize <= frame.y || y >= frame.bottom()) continue;
        cells.push_back(
            {index, owner->getItem(this, index), x, y, x + IconOffset, y + IconOffset, owner->isAllowed(index)}
        );
    }
    return cells;
}

void InventoryPane::render(Minecraft* minecraft, int xm, int ym) {
    followPointer((float)xm, minecraft->gui.pointerY());

    const IntRectangle inside = frame.inset(Frames::Border);
    Frames::draw(minecraft, Frames::List, frame);
    fill(inside.x, inside.y, inside.right(), inside.bottom(), Colors::ListBottom);
    if (count == 0 && !emptyText.empty()) renderEmptyText(*minecraft->font);

    const Cells cells = getVisibleCells();
    glEnable2(GL_SCISSOR_TEST);
    minecraft->gui.setScissorRect(inside);
    glDisable2(GL_ALPHA_TEST);
    renderCells(minecraft, cells);
    glEnable2(GL_BLEND);
    renderIcons(minecraft, cells);
    renderMarker(cells);
    if (!minecraft->isCreativeMode()) renderCounts(minecraft, cells);
    renderDamage(cells);
    glDisable2(GL_SCISSOR_TEST);

    // Cells that fit can be pulled over an edge, too
    ScrollDecor decor;
    decor.drawEdges(inside, scroll.getOffset(), getContentHeight() - area.h - scroll.getOffset());
    if (!scroll.canScroll()) return;
    decor.drawFramedBar(
        inside.right() - ScrollListLayout::BarMargin, inside.y, inside.h, getContentHeight() + inside.h - area.h,
        scroll.getOffset(), scroll.getBrightness()
    );
}

void InventoryPane::renderCells(Minecraft* minecraft, const Cells& cells) {
    const auto drawCell = [&](const Cell& cell) {
        Frames::draw(minecraft, Frames::Cell, cell.x, cell.y, (float)CellSize, (float)CellSize);
    };
    Tesselator& t = Tesselator::instance;
    glColor4f2(1.f, 1.f, 1.f, 1.f);
    t.beginOverride();
    for (const Cell& cell : cells)
        drawCell(cell);
    t.endOverrideAndDraw();

    for (const Cell& cell : cells)
        if (cell.index == hoveredIndex && cell.item && cell.isAllowed)
            drawInState(ControlState::Hovered, [&] { drawCell(cell); });
}

void InventoryPane::renderIcons(Minecraft* minecraft, const Cells& cells) {
    std::vector<ItemRenderer::GuiItem> icons;
    for (const Cell& cell : cells) {
        float light = cell.isAllowed ? 1 : ForbiddenLight;
        if (cell.isAllowed && cell.index == movedIndex) light -= movedTicks * 0.06f;
        icons.emplace_back(cell.item, cell.iconX, cell.iconY, 16.0f, light);
    }
    ItemRenderer::renderGuiItems(minecraft->textures, icons);
}

void InventoryPane::renderMarker(const Cells& cells) {
    for (const Cell& cell : cells) {
        if (cell.index != markerIndex) continue;
        fill(cell.iconX, cell.y, cell.iconX + 16, cell.y + 2, ControlColors::MoveTrack);
        fill(cell.iconX, cell.y, cell.iconX + 16 * markerShare, cell.y + 2, ControlColors::Done);
        glEnable2(GL_BLEND);
    }
}

void InventoryPane::renderCounts(Minecraft* minecraft, const Cells& cells) {
    Tesselator& t = Tesselator::instance;
    t.beginOverride();
    for (const Cell& cell : cells)
        if (cell.item)
            SmallText::drawCount(*minecraft->font, cell.item->count, cell.iconX - 1, cell.iconY - 1, cell.isAllowed);
    glEnable2(GL_BLEND);
    t.endOverrideAndDraw();
}

void InventoryPane::renderDamage(const Cells& cells) {
    Tesselator& t = Tesselator::instance;
    t.beginOverride();
    for (const Cell& cell : cells)
        if (cell.item && !cell.item->isNull())
            ItemRenderer::renderGuiItemDecorations(
                cell.item, cell.iconX, cell.iconY, cell.isAllowed ? 1 : ForbiddenLight
            );
    glDisable2(GL_TEXTURE_2D);
    t.endOverrideAndDraw();
    glEnable2(GL_TEXTURE_2D);
}

void InventoryPane::renderEmptyText(Font& font) {
    constexpr int LineHeight = 10, TextMargin = 12;
    const std::vector<std::string> lines = font.wrapWords(emptyText, (float)(frame.w - 2 * TextMargin));
    int y = frame.y + (frame.h - LineHeight * (int)lines.size()) / 2;
    for (const std::string& line : lines) {
        drawCenteredString(&font, line, frame.x + frame.w / 2, y, Colors::Dim);
        y += LineHeight;
    }
}
