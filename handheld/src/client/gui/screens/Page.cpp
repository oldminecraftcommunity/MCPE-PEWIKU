#include "Page.h"
#include "PageScreen.h"
#include "../components/TextField.h"
#include "../components/rows/CaptionedRow.h"
#include "../../../locale/I18n.h"

Page::Page(PageScreen& screen, const std::string& titleId)
    : screen(screen), titleId(titleId), minecraft(screen.getMinecraft()), font(screen.getFont()) {}

Page::~Page() = default;

CaptionedRow& Page::addField(const std::string& captionId, TextField* field, const std::string& hintId) {
    field->name = I18n::get(captionId);
    if (!hintId.empty()) field->hint = I18n::get(hintId);
    return rows.addChild(new CaptionedRow(font, field->name, field, CaptionedRow::InForm));
}

void Page::addSpace(int height) {
    rows.addChild(new GuiElement(0, height));
}

HeaderButton& Page::setAction(HeaderButton* button) {
    action.reset(button);
    return *button;
}
