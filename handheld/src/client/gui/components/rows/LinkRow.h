#pragma once

#include "../buttons/Button.h"
#include "../../style/Icons.h"
#include <string>

// Opens a page of its own: a sign, a name, a value and an arrow
class LinkRow : public Button
{
public:
    static constexpr int PlateHeight = 22, Gap = 3; // the gap under the plate belongs to the row

    LinkRow(const Icon& icon, const std::string& text, const std::string& value = "");

    std::string text, value;
    int inset = 0;

protected:
    void renderBackground(Minecraft* minecraft, ControlState state) override;
    void renderFace(Minecraft* minecraft, ControlState state) override;

private:
    IntRectangle getPlate() const { return {x + inset, y, width - 2 * inset, PlateHeight}; }

    const Icon icon;
};
