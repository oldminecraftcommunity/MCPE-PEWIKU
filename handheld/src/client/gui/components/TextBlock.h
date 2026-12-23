#pragma once

#include "GuiElement.h"
#include <string>
#include <vector>

class Font;

// Paragraphs centred in a column, each in its own colour
class TextBlock : public GuiElement
{
public:
    static constexpr int ParagraphGap = 6;

    // An empty text adds nothing
    void add(const std::string& text, int color);
    // Breaks the lines for the width and takes their height
    void wrap(Font& font);
    void render(Minecraft* minecraft, int xm, int ym) override;

private:
    struct Paragraph {
        std::string text;
        int color;
        std::vector<std::string> lines;
    };
    std::vector<Paragraph> paragraphs;
    int lineHeight = 0;
};
