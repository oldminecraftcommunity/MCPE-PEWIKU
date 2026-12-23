#include "HeaderBar.h"
#include "HeaderBarLayout.h"
#include "buttons/Button.h"
#include "../Font.h"
#include "../style/GuiColors.h"
#include "../style/Sheet.h"
#include "../../Minecraft.h"
#include "../../renderer/Textures.h"
#include "../../../locale/I18n.h"

constexpr int Margin = 4; // around the buttons

HeaderBar::HeaderBar(const std::string& titleId) : GuiElement(0, Height), titleId(titleId) {}

void HeaderBar::layout(Font& font) {
    int leftEnd = x + Margin, rightEnd = x + width - Margin;
    for (Button* button : left) {
        if (!button->visible) continue;
        button->translate(font);
        button->x = leftEnd;
        button->y = y + Margin;
        leftEnd += button->width + Margin;
    }
    for (Button* button : right) {
        if (!button->visible) continue;
        button->translate(font);
        button->x = rightEnd - button->width;
        button->y = y + Margin;
        rightEnd = button->x - Margin;
    }

    title = I18n::get(titleId);
    const auto place = HeaderBarLayout::placeTitle(leftEnd, rightEnd, x, width, font.width(title));
    title = font.cutToWidth(title, (float)place.width);
    titleX = place.x;
}

void HeaderBar::render(Minecraft* minecraft, int, int) {
    minecraft->textures->loadAndBindTexture(Sheets::Touch.name);
    glColor4f2(1, 1, 1, 1);
    blit(x, y, 150, 26, 2, height - 1, 2, 25);
    blit(x + 2, y, 153, 26, width - 4, height - 1, 8, 25);
    blit(x + width - 2, y, 162, 26, 2, height - 1, 2, 25);

    // The shadow under the bar
    glEnable2(GL_BLEND);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    blit(x, y + height - 1, 153, 52, width, 3, 8, 3);

    drawString(minecraft->font, title, titleX, y + (height - 8) / 2, GuiColors::Text);
}
