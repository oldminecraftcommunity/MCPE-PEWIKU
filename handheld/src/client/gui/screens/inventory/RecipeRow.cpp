#include "RecipeRow.h"
#include "CraftableItem.h"
#include "../../Font.h"
#include "../../style/Frames.h"
#include "../../style/SmallText.h"
#include "../../../Minecraft.h"
#include "../../../renderer/entity/ItemRenderer.h"

constexpr int TextColor = 0xfff0f0f0, MissingTextColor = 0xff928a87;
constexpr int FlatRowColor = 0xff454140;

RecipeRow::RecipeRow(const CraftableItem& item) : Button(0, 22), item(item) {}

void RecipeRow::renderBackground(Minecraft* minecraft, ControlState state) {
    const IntRectangle area = getArea();
    const bool isHovered = state == ControlState::Hovered;
    if (item.canCraft())
        drawShaded(chosen ? 1.0f : 0.8f, isHovered, [&] { Frames::draw(minecraft, Frames::Raised, area); });
    else if (isHovered || chosen)
        fill(area.x, area.y, area.right(), area.bottom(), FlatRowColor);
    glEnable2(GL_BLEND);
    if (chosen) Frames::draw(minecraft, Frames::Chosen, area);
}

void RecipeRow::renderFace(Minecraft* minecraft, ControlState state) {
    Font* font = minecraft->font;
    const int color = item.canCraft() ? TextColor : MissingTextColor;
    ItemRenderer::renderGuiItem(
        minecraft->textures, &item.result, x + 5.0f, y + 3.0f, 16, item.canCraft() ? 1.0f : 0.5f
    );

    const std::string owned = item.owned > 0 ? SmallText::formatCount(item.owned) : "";
    const float ownedX = x + width - 5 - SmallText::getWidth(*font, owned);
    const int nameX = x + 26;
    drawString(font, font->cutToWidth(item.name, ownedX - 2 - nameX), nameX, y + (height - 8) / 2, color);
    SmallText::draw(*font, owned, ownedX, y + height - 8.0f, color);
}
