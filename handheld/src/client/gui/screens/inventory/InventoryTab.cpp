#include "InventoryTab.h"
#include "../../style/Frames.h"
#include "../../../Minecraft.h"
#include "../../../renderer/entity/ItemRenderer.h"

constexpr float IconSize = 16;

InventoryTab::InventoryTab(const ItemInstance& icon, bool isOnTheRight) : icon(icon), isOnTheRight(isOnTheRight) {}

void InventoryTab::renderBackground(Minecraft* minecraft, ControlState state) {
    IntRectangle area = getArea();
    if (isPressed(state)) {
        // The side at the panel stays
        area = IntRectangle(isOnTheRight ? area.x : area.x + 1, area.y + 1, area.w - 1, area.h - 2);
    }
    const float shade = chosen ? 1.0f : isPressed(state) ? 0.6f : 0.75f;
    drawShaded(shade, state == ControlState::Hovered, [&] {
        Frames::draw(minecraft, isOnTheRight ? NewFrames::PanelTabRight : NewFrames::PanelTab, area);
    });
}

void InventoryTab::renderFace(Minecraft* minecraft, ControlState state) {
    const bool isBright = chosen || state == ControlState::Hovered;
    const float size = isPressed(state) ? IconSize * PressedScale : IconSize;
    ItemRenderer::renderGuiItem(
        minecraft->textures, &icon, x + (width - size) / 2, y + (height - size) / 2, size, isBright ? 1.0f : 0.7f
    );
}

bool InventoryTab::isPressed(ControlState state) const {
    return state == ControlState::Pressed && !chosen;
}
