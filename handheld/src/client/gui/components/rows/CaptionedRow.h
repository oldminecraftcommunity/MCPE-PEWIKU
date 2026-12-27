#pragma once

#include "../GuiElementContainer.h"
#include <string>
#include <vector>

class Font;

// A name, one control under it over the whole width, and sometimes a note: a choice in the settings, a field of a form
class CaptionedRow : public GuiElementContainer
{
public:
    struct Spaces {
        int above, below;
        int inset; // at both sides
    };
    static constexpr Spaces InSettings = {3, 3, 8};
    static constexpr Spaces InForm = {0, 7, 0};

    CaptionedRow(Font& font, const std::string& caption, GuiElement* control, const Spaces& spaces);

    // Call setupPositions of the list after that
    void setNote(const std::string& text) { note = text; }

    void setupPositions() override;
    void render(Minecraft* minecraft, int xm, int ym) override;

private:
    Font& font;
    const std::string caption;
    GuiElement& control;
    const Spaces spaces;
    std::string note;
    std::vector<std::string> noteLines;
};
