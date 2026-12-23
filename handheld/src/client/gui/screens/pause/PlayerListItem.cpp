#include "PlayerListItem.h"
#include "../../Font.h"
#include "../../style/GuiColors.h"
#include "../../../Minecraft.h"

PlayerListItem::PlayerListItem(const std::string& name, bool isLocal)
    : GuiElement(0, 14), name(name), isLocal(isLocal) {}

void PlayerListItem::render(Minecraft* minecraft, int, int) {
    fill(x, y, x + width, y + height - 1, GuiColors::Row);
    Font* font = minecraft->font;
    drawString(font, font->cutToWidth(name, width - 6.0f), x + 3, y + 3, isLocal ? GuiColors::Hint : GuiColors::White);
}
