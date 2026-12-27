#pragma once

#include "../../../../world/item/ItemInstance.h"
#include "../../../../world/level/storage/LevelStorageSource.h"
#include <string>

class Minecraft;

// The worlds of the player, without the copies of the worlds of servers
namespace SavedWorlds {
/// @return The last played one is the first
LevelSummaryList find(Minecraft& minecraft);
std::string getSnapshotPath(Minecraft& minecraft, const LevelSummary& world);
/// Stands in the place of the snapshot until there is one
ItemInstance getIcon(const LevelSummary& world);
void play(Minecraft& minecraft, const LevelSummary& world);
} // namespace SavedWorlds
