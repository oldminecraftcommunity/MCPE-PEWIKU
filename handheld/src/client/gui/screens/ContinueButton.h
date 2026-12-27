#pragma once

#include "../components/FilePicture.h"
#include "../components/buttons/TextButton.h"
#include "../../../world/item/ItemInstance.h"
#include <optional>

// The large button of the main menu: the last world with its snapshot. Without a world it has only a text.
class ContinueButton : public TextButton
{
public:
    ContinueButton();

    /// @param icon Stands in the place of the snapshot until there is one
    void
    setWorld(Textures& textures, const std::string& name, const std::string& snapshotPath, const ItemInstance& icon);

protected:
    void renderFace(Minecraft* minecraft, ControlState state) override;

private:
    std::string world;
    std::optional<FilePicture> snapshot;
    ItemInstance icon;
};
