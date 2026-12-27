#pragma once

#include "PlayRow.h"
#include "SavedWorlds.h"
#include "../../components/FilePicture.h"

// A world of the player with its last snapshot, or with the icon of the game mode before the first one
class WorldRow : public PlayRow
{
public:
    WorldRow(Minecraft* minecraft, const LevelSummary& world);

protected:
    void renderFace(Minecraft* minecraft, ControlState state) override;

private:
    const LevelSummary world;
    const ItemInstance icon;
    const std::string description, size;
    FilePicture snapshot;
};
