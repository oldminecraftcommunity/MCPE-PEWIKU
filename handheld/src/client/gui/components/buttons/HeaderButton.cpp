#include "HeaderButton.h"
#include "../../Font.h"
#include "../../../../locale/I18n.h"

HeaderButton::HeaderButton(const std::string& textId, ButtonColor color) : TextButton("", color), textId(textId) {
    height = Height;
}

void HeaderButton::translate(Font& font) {
    msg = I18n::get(textId);
    width = font.width(msg) + 10;
}
