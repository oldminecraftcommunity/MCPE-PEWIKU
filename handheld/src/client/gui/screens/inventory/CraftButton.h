#pragma once
#include "../../components/buttons/TextButton.h"
#include "../../../../world/item/ItemInstance.h"

// "Create" with the count and the icon of the result
class CraftButton : public TextButton
{
public:
    CraftButton();
    void setResult(const ItemInstance& item) { result = item; }

protected:
    void renderFace(Minecraft* minecraft, ControlState state) override;

private:
    ItemInstance result;
};
