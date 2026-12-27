#pragma once

#include "../GuiElementContainer.h"

class TextButton;

// A field or a value and what to do with it. The rows of a list have buttons of the same width.
class RowWithButton : public GuiElementContainer
{
public:
    struct Spaces {
        int above, below;
        int inset; // at both sides
        int gap;   // to the button
    };

    RowWithButton(GuiElement* content, TextButton* button, int buttonWidth, const Spaces& spaces);
    void setupPositions() override;

private:
    GuiElement& content;
    TextButton& button;
    const Spaces spaces;
};
