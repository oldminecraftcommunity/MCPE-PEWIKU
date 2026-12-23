#pragma once

#include "MenuScreen.h"
#include "../components/ScrollList.h"
#include "../components/form/FieldRow.h"

class TextBox;

// A menu screen with rows to fill in. The main action, if there is one, stands in the corner of the header.
class FormScreen : public MenuScreen
{
public:
    void setupPositions() override;

protected:
    explicit FormScreen(const std::string& titleId);

    FieldRow& addField(const std::string& labelId);
    TextBox&
    addTextBox(const std::string& labelId, const std::string& text, int maxLength, const std::string& hintId = "");
    // The keys start at the action, so that Enter is enough for a form that is fine as it is
    void setAction(HeaderButton& action);
    void addBackToKeys() { tabOrder.push_back(&back); }

    ScrollList rows;
};
