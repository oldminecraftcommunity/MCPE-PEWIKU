#pragma once

#include "../GuiElementContainer.h"
#include <string>

class Font;
class HeaderButton;

// The name of a part of a list with a line after it. At the end there can be a value or a button.
class SectionTitle : public GuiElementContainer
{
public:
    // Above a title that is not the first one: after options, after plates
    static constexpr int AfterOptions = 6, AfterPlates = 3, WithButton = 1;

    explicit SectionTitle(const std::string& text, int spaceAbove = 0);

    void setValue(const std::string& text) { value = text; }
    void setButton(Font& font, HeaderButton* newButton);

    void setupPositions() override;
    void render(Minecraft* minecraft, int xm, int ym) override;

private:
    const std::string text;
    const int spaceAbove;
    std::string value;
    HeaderButton* button = nullptr;
};
