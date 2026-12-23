#pragma once

#include "../../components/buttons/Button.h"

class CraftableItem;

// Something to craft in the list of recipes. What can be crafted stands out of the list, the rest lies on its bottom.
class RecipeRow : public Button
{
public:
    explicit RecipeRow(const CraftableItem& item);

protected:
    void renderBackground(Minecraft* minecraft, ControlState state) override;
    void renderFace(Minecraft* minecraft, ControlState state) override;

private:
    const CraftableItem& item;
};
