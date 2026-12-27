#include "ScreenHeader.h"
#include "HeaderBarLayout.h"
#include "buttons/Button.h"
#include "../Font.h"
#include "../style/Icons.h"
#include "../style/Colors.h"
#include "../../Minecraft.h"
#include "../../../locale/I18n.h"

constexpr int ButtonMargin = 4, ButtonTop = 3;
constexpr int TextTop = 9, NoteMargin = 8, PadlockSpace = 11;

ScreenHeader::ScreenHeader(const std::string& titleId, const std::string& secondTitleId) : GuiElement(0, Height) {
    titles.emplace_back().id = titleId;
    if (!secondTitleId.empty()) titles.emplace_back().id = secondTitleId;
}

void ScreenHeader::setNote(const std::string& text, bool isLocked) {
    note = text;
    isNoteLocked = isLocked;
}

void ScreenHeader::layout(Font& font) {
    int leftEnd = x + ButtonMargin, rightEnd = x + width - ButtonMargin;
    for (Button* button : left) {
        if (!button->visible) continue;
        button->translate(font);
        button->x = leftEnd;
        button->y = y + ButtonTop;
        leftEnd += button->width + ButtonMargin;
    }
    for (Button* button : right) {
        if (!button->visible) continue;
        button->translate(font);
        button->x = rightEnd - button->width;
        button->y = y + ButtonTop;
        rightEnd = button->x - ButtonMargin;
    }
    if (!note.empty()) rightEnd = x + width - 2 * NoteMargin - font.width(note) - (isNoteLocked ? PadlockSpace : 0);

    const int count = (int)titles.size();
    for (int i = 0; i < count; ++i) {
        const int partX = x + width * i / count, partEnd = x + width * (i + 1) / count;
        const int from = i == 0 ? leftEnd : partX + ButtonMargin;
        const int to = i == count - 1 ? rightEnd : partEnd - ButtonMargin;
        const std::string text = I18n::get(titles[i].id);
        const auto place = HeaderBarLayout::placeTitle(from, to, partX, partEnd - partX, font.width(text));
        titles[i].text = font.cutToWidth(text, (float)place.width);
        titles[i].x = place.x;
    }
}

void ScreenHeader::render(Minecraft* minecraft, int, int) {
    const int bottom = y + Height - 1;
    fill(x, y, x + width, bottom, Colors::Header);
    fill(x, y, x + width, y + 1, Colors::HeaderTop);
    fill(x, bottom - 1, x + width, bottom, Colors::HeaderBottom);
    fill(x, bottom, x + width, bottom + 1, Colors::Line);
    if (titles.size() > 1) {
        const int middle = x + width / 2;
        fill(middle - 1, y + 1, middle, bottom - 1, Colors::HeaderBottom);
        fill(middle, y + 1, middle + 1, bottom - 1, Colors::HeaderTop);
    }

    Font* font = minecraft->font;
    for (const Title& title : titles)
        drawString(font, title.text, title.x, y + TextTop, Colors::White);

    if (note.empty()) return;
    const int noteX = x + width - NoteMargin - font->width(note);
    drawString(font, note, noteX, y + TextTop, Colors::Dim);
    if (isNoteLocked)
        Icons::drawWithShadow(
            minecraft, NewIcons::Lock, (float)(noteX - PadlockSpace), (float)(y + TextTop - 1), Colors::Dim
        );
}
