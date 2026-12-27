#pragma once

#include "../GuiElement.h"
#include <string>

// A name and a value that can only be read. The name of a player has its face.
class ValueRow : public GuiElement
{
public:
    static constexpr int Height = 22;

    ValueRow(const std::string& text, const std::string& value, bool hasFace = false);
    void render(Minecraft* minecraft, int xm, int ym) override;

    std::string text, value;
    int leftInset = 0, rightInset = 0;
    bool isBright;             // the name of a player, but not of a banned one
    bool isValueSpare = false; // gives way to a long name

private:
    const bool hasFace;
};
