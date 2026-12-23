#pragma once

#include "PlayRow.h"
#include "../../components/FilePicture.h"
#include "../../../../world/level/storage/LevelStorageSource.h"

// A world of the player with its last snapshot, or with the icon of the game mode before the first one
class WorldRow : public PlayRow
{
public:
    WorldRow(Minecraft* minecraft, const LevelSummary& world);

protected:
    void renderFace(Minecraft* minecraft, ControlState state) override;

private:
    void play(Minecraft* minecraft);

    const LevelSummary world;
    const bool isCreative;
    const std::string description, size;
    FilePicture snapshot;
};
