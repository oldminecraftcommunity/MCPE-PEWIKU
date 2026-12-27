#include "ContinueButton.h"
#include "../Font.h"
#include "../style/Colors.h"
#include "../style/Icons.h"
#include "../../Minecraft.h"
#include "../../renderer/entity/ItemRenderer.h"

ContinueButton::ContinueButton() : TextButton("", ButtonColor::Green) {}

void ContinueButton::setWorld(
    Textures& textures, const std::string& name, const std::string& snapshotPath, const ItemInstance& newIcon
) {
    world = name;
    icon = newIcon;
    snapshot.emplace(textures, snapshotPath);
}

void ContinueButton::renderFace(Minecraft* minecraft, ControlState state) {
    if (!snapshot) {
        TextButton::renderFace(minecraft, state);
        return;
    }
    constexpr int PictureMargin = 4, PictureSize = 26, TextX = 37, ArrowMargin = 13;
    const int down = isDown(state) ? 1 : 0;
    const IntRectangle picture(x + PictureMargin, y + PictureMargin + down, PictureSize, PictureSize);
    if (snapshot->isLoaded())
        snapshot->draw(picture);
    else
        ItemRenderer::renderGuiItem(
            minecraft->textures, &icon, picture.x + 1.0f, picture.y + 1.0f, PictureSize - 2.0f, 1
        );

    Font* font = minecraft->font;
    const int arrowX = x + width - ArrowMargin, space = arrowX - 4 - (x + TextX);
    drawString(font, font->cutToWidth(msg, (float)space), x + TextX, y + 7 + down, Colors::White);
    drawString(font, font->cutToWidth(world, (float)space), x + TextX, y + 19 + down, Colors::OnGreen);
    Icons::drawWithShadow(minecraft, NewIcons::Next, (float)arrowX, y + 13.0f + down, Colors::White);
}
