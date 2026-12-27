#pragma once

#include "GuiElementContainer.h"
#include "../../../world/item/ItemInstance.h"
#include <functional>
#include <string>

class ChoicePart;
class Font;

// One of several on a common plate, all of them are in sight. The chosen one is a hollow in it.
class ChoiceStrip : public GuiElementContainer
{
public:
    struct Choice {
        std::string text;
        ItemInstance item = ItemInstance(); // before the text
        bool isLocked = false;              // is there only to be seen
        int places = 1;                     // in a strip with columns
    };

    // With columns the parts stand in lines of so many equal places, else they share the width, in several lines when
    // the texts are too long for one
    explicit ChoiceStrip(Font& font, int columns = 0);

    void add(const Choice& choice);
    // Nothing is chosen with -1
    void choose(int index);
    int getChosen() const { return chosen; }
    void setActive(bool isActive);

    // Before that the choice has changed
    std::function<void(int)> onChoose;

    // Sets the height
    void setupPositions() override;
    void render(Minecraft* minecraft, int xm, int ym) override;

private:
    ChoicePart& at(int index) const;

    Font& font;
    const int columns;
    int chosen = -1;
    IntRectangle plate;
};
