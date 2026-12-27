#pragma once

#include "GuiElement.h"
#include <string>
#include <vector>

class Font;

// A row of a list with nothing but a text
class TextRow : public GuiElement
{
public:
    TextRow(Font& font, const std::string& text, int color);

    void setupPositions() override;
    void render(Minecraft* minecraft, int xm, int ym) override;

    int inset = 0; // at both sides
    int above = 3, below = 3;

private:
    Font& font;
    const std::string text;
    const int color;
    std::vector<std::string> lines;
};
