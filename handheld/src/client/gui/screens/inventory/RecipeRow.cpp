#include "RecipeRow.h"
#include "CraftableItem.h"
#include "../../Font.h"
#include "../../style/Colors.h"
#include "../../style/Frames.h"
#include "../../style/SmallText.h"
#include "../../../Minecraft.h"
#include "../../../renderer/entity/ItemRenderer.h"

constexpr float MissingLight = 0.4f, ChosenMissingLight = 0.5f; // of the icon

RecipeRow::RecipeRow(const CraftableItem& item) : Button(0, 22), item(item) {}

void RecipeRow::renderBackground(Minecraft* minecraft, ControlState state) {
    const IntRectangle area = getArea();
    if (chosen)
        Frames::draw(minecraft, NewFrames::Row, area);
    else if (state == ControlState::Hovered)
        fill(area, Colors::RowHover);
    glEnable2(GL_BLEND);
}

void RecipeRow::renderFace(Minecraft* minecraft, ControlState state) {
    Font* font = minecraft->font;
    const bool canCraft = item.canCraft();
    const int color =
        canCraft ? (chosen ? (int)Colors::White : (int)Colors::Text) : (int)(chosen ? Colors::Dim : Colors::Missing);
    const float light = canCraft ? 1 : chosen ? ChosenMissingLight : MissingLight;
    ItemRenderer::renderGuiItem(minecraft->textures, &item.result, x + 5.0f, y + 3.0f, 16, light);

    const std::string owned = item.owned > 0 ? SmallText::formatCount(item.owned) : "";
    const float ownedX = x + width - 5 - SmallText::getWidth(*font, owned);
    const int nameX = x + 26;
    drawString(font, font->cutToWidth(item.name, ownedX - 2 - nameX), nameX, y + (height - 8) / 2, color);
    SmallText::draw(*font, owned, ownedX, y + height - 8.0f, color);
}
