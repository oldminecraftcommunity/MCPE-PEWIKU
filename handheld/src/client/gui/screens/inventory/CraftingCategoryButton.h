#pragma once
#include "../../components/buttons/IconButton.h"

// Opens a category of recipes. The chosen one sinks and has no border with the list to the right of it.
class CraftingCategoryButton : public IconButton
{
public:
    explicit CraftingCategoryButton(const Icon& icon);

    static constexpr int Size = 24, GapToList = 2;

protected:
    void renderBackground(Minecraft* minecraft, ControlState state) override;
    void renderFace(Minecraft* minecraft, ControlState state) override;

private:
    IntRectangle getFace() const { return IntRectangle(x, y, Size, Size); }
};
