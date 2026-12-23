#pragma once

#include "TextButton.h"

// A button in a header, as wide as its text in the current language
class HeaderButton : public TextButton
{
public:
    static constexpr int Height = 18;

    explicit HeaderButton(const std::string& textId, ButtonColor color = ButtonColor::Grey);
    void translate(Font& font) override;

private:
    const std::string textId;
};
