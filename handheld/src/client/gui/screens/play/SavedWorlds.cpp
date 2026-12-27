#include "SavedWorlds.h"
#include "../ProgressScreen.h"
#include "../../../Minecraft.h"
#include "../../../renderer/WorldSnapshot.h"
#include "../../../../world/item/Item.h"
#include "../../../../world/level/LevelSettings.h"
#include "../../../../world/level/tile/Tile.h"
#include <algorithm>

LevelSummaryList SavedWorlds::find(Minecraft& minecraft) {
    LevelSummaryList worlds;
    minecraft.getLevelSource()->getLevelList(worlds);
    std::erase_if(worlds, [](const LevelSummary& world) { return LevelStorageSource::isTempLevelId(world.id); });
    std::sort(worlds.begin(), worlds.end());
    return worlds;
}

std::string SavedWorlds::getSnapshotPath(Minecraft& minecraft, const LevelSummary& world) {
    return minecraft.getLevelSource()->getLevelFolder(world.id) + "/" + WorldSnapshot::FileName;
}

ItemInstance SavedWorlds::getIcon(const LevelSummary& world) {
    return world.gameType == GameType::Creative ? ItemInstance(Tile::redBrick) : ItemInstance(Item::sword_iron);
}

void SavedWorlds::play(Minecraft& minecraft, const LevelSummary& world) {
    if (minecraft.isLookingForMultiplayer) minecraft.cancelLocateMultiplayer();
    minecraft.selectLevel(world.id, world.name, LevelSettings::None());
    minecraft.hostMultiplayer();
    minecraft.setScreen(new ProgressScreen(Loading::Purpose::SavedWorld, world.name));
}
