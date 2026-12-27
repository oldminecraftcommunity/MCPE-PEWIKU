#include "FormScreen.h"
#include "../components/TextBox.h"
#include "../components/form/FormLayout.h"
#include "../../../locale/I18n.h"

FormScreen::FormScreen(const std::string& titleId) : MenuScreen(titleId) {
    rows.endSpace = FormLayout::EndSpace;
    rows.gap = FormLayout::RowGap;
    list = &rows;
}

FieldRow& FormScreen::addField(const std::string& labelId) {
    return rows.addChild(new FieldRow(*font, labelId.empty() ? "" : I18n::get(labelId)));
}

TextBox&
FormScreen::addTextBox(const std::string& labelId, const std::string& text, int maxLength, const std::string& hintId) {
    TextBox& box = addField(labelId).add(new TextBox(text, maxLength));
    box.name = I18n::get(labelId);
    if (!hintId.empty()) box.hint = I18n::get(hintId);
    tabOrder.push_back(&box);
    return box;
}

void FormScreen::setAction(HeaderButton& action) {
    addHeaderButton(action);
    tabIndex = (int)tabOrder.size();
    tabOrder.push_back(&action);
}

void FormScreen::setupPositions() {
    MenuScreen::setupPositions();
    const auto page = PageLayout::calculate(width, height, false, PageLayout::Form);
    if (const TextBox* box = getBoxOverKeyboard())
        rows.placeForTyping(page, height / 2, *box);
    else
        rows.place(page);
}
