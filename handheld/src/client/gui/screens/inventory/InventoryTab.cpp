#include "InventoryTab.h"
#include "../../style/Colors.h"
#include "../../style/Frames.h"
#include "../../../Minecraft.h"
#include "../../../renderer/entity/ItemRenderer.h"

constexpr float IconSize = 16;

void InventoryTab::renderBackground(Minecraft* minecraft, ControlState state) {
    IntRectangle area = getArea();
    if (isPressed(state)) {
        // The side at the panel stays
        area = IntRectangle(isOnTheRight ? area.x : area.x + 1, area.y + 1, area.w - 1, area.h - 2);
    }
    const float shade = chosen ? 1.0f : isPressed(state) ? 0.6f : 0.75f;
    drawShaded(shade, state == ControlState::Hovered, [&] {
        Frames::draw(minecraft, isOnTheRight ? Frames::PanelTabRight : Frames::PanelTab, area);
    });
}

void InventoryTab::renderFace(Minecraft* minecraft, ControlState state) {
    const float size = isPressed(state) ? IconSize * PressedScale : IconSize;
    const bool isBright = chosen || state == ControlState::Hovered;
    renderIcon(minecraft, x + (width - size) / 2, y + (height - size) / 2, size, isBright);
}

bool InventoryTab::isPressed(ControlState state) const {
    return state == ControlState::Pressed && !chosen;
}

void PageTab::renderIcon(Minecraft* minecraft, float left, float top, float size, bool isBright) {
    ItemRenderer::renderGuiItem(minecraft->textures, &icon, left, top, size, isBright ? 1.0f : 0.7f);
}

void ActionTab::renderIcon(Minecraft* minecraft, float left, float top, float size, bool isBright) {
    const int color = isBright ? Colors::White : Colors::Count;
    Icons::drawWithShadow(minecraft, icon, left, top, color, size / icon.rect.w);
}
