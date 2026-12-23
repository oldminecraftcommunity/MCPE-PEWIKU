#include "ChoiceButton.h"
#include "../../Font.h"
#include "../../style/Icons.h"
#include "../../../Minecraft.h"
#include "../../../renderer/entity/ItemRenderer.h"

constexpr int Padding = 5, IconSize = 16, IconGap = 4;

ChoiceButton::ChoiceButton(const std::string& msg, const ItemInstance& icon) : TextButton(msg), icon(icon) {}

void ChoiceButton::lock() {
    isLocked = true;
    active = false;
}

void ChoiceButton::renderFace(Minecraft* minecraft, ControlState state) {
    Font* font = minecraft->font;
    const int color = ButtonSkin::getTextColor(state, this->color);
    const int down = isDown(state) ? 1 : 0;
    const int textY = y + (height - 8) / 2 + down;

    int space = width - 2 * Padding;
    if (isLocked) {
        const int lockWidth = Icons::Padlock.rect.w;
        Icons::draw(minecraft, Icons::Padlock, (float)(x + width - Padding - lockWidth), (float)textY, color);
        space -= lockWidth + 2;
    }
    const int iconWidth = icon.isNull() ? 0 : IconSize + IconGap;
    const std::string label = font->cutToWidth(msg, (float)(space - iconWidth));
    const int left = x + Padding + (space - iconWidth - font->width(label)) / 2;
    if (iconWidth > 0)
        ItemRenderer::renderGuiItem(
            minecraft->textures, &icon, (float)left, (float)(y + (height - IconSize) / 2 + down), IconSize, 1
        );
    drawString(font, label, left + iconWidth, textY, color);
}
