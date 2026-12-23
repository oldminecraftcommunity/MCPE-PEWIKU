#pragma once

#include "TextButton.h"
#include "../../../../world/item/ItemInstance.h"

// One of several choices side by side. It can have an item as its icon. A locked one is there only to be seen.
class ChoiceButton : public TextButton
{
public:
    explicit ChoiceButton(const std::string& msg, const ItemInstance& icon = ItemInstance());
    void lock();

protected:
    void renderFace(Minecraft* minecraft, ControlState state) override;

private:
    const ItemInstance icon;
    bool isLocked = false;
};
