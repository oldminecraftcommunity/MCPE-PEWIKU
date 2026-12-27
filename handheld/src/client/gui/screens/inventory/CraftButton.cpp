#include "CraftButton.h"
#include "../../../Minecraft.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../../locale/I18n.h"

CraftButton::CraftButton() : TextButton(I18n::get("inventoryScreen.craft"), ButtonColor::Green) {}

void CraftButton::renderFace(Minecraft* minecraft, ControlState state) {
    constexpr int IconSize = 16, Gap = 5;
    const std::string count = std::to_string(result.count) + "x";

    Font* font = minecraft->font;
    const int textColor = ButtonSkin::getTextColor(state, color);
    const int countX = font->width(msg) + Gap;
    const int iconX = countX + font->width(count) + 1;
    const int left = x + (width - iconX - IconSize) / 2;
    const int top = y + height / 2 + (isDown(state) ? 1 : 0);

    drawString(font, msg, left, top - 4, textColor);
    drawString(font, count, left + countX, top - 4, textColor);
    ItemRenderer::renderGuiItem(
        minecraft->textures, &result, (float)(left + iconX), (float)(top - IconSize / 2), IconSize, active ? 1.0f : 0.5f
    );
}
