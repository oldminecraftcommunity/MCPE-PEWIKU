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

void PageTab::renderFace(Minecraft* minecraft, ControlState state) {
    const float size = isPressed(state) ? IconSize * PressedScale : IconSize;
    ItemRenderer::renderGuiItem(
        minecraft->textures, &icon, x + (width - size) / 2, y + (height - size) / 2, size, isBright(state) ? 1.0f : 0.7f
    );
}

void ActionTab::renderFace(Minecraft* minecraft, ControlState state) {
    const float left = x + (width - icon.rect.w) / 2.0f, top = y + (height - icon.rect.h) / 2.0f;
    Icons::drawWithShadow(minecraft, icon, left, top, isBright(state) ? Colors::White : Colors::Count);
}

bool InventoryTab::isPressed(ControlState state) const {
    return state == ControlState::Pressed && !chosen;
}

bool InventoryTab::isBright(ControlState state) const {
    return chosen || state == ControlState::Hovered;
}
