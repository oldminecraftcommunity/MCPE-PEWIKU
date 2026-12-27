#include "SavedWorld.h"

#include <algorithm>
#include <utility>

#include "../entity/player/PlayerTags.h"
#include "../level/storage/LevelStorageSource.h"

SavedWorld::SavedWorld(LevelStorageSource& worlds, const std::string& levelId, int usualDifficulty)
    : worlds(worlds),
      levelId(levelId),
      isLoaded(worlds.getLevelData(levelId, data)),
      guests(worlds.getLevelFolder(levelId)) {
    if (!data.hasDifficulty()) data.setDifficulty(usualDifficulty);
}

std::vector<WorldPlayer>& SavedWorld::getLoadedPlayers() const {
    if (players) return *players;
    players.emplace();
    if (!isLoaded) return *players;

    if (const std::optional<CompoundTag>& tag = data.getLoadedPlayerTag())
        players->push_back({HostId, tag->getString(PlayerTags::Name), PlayerTags::getGameType(*tag), true});
    for (const int id : guests.getIds())
        if (const std::optional<CompoundTag> tag = guests.read(id))
            players->push_back({id, tag->getString(PlayerTags::Name), PlayerTags::getGameType(*tag)});
    return *players;
}

void SavedWorld::setName(const std::string& name) {
    data.setLevelName(name);
    changed();
}

void SavedWorld::changed() {
    if (isLoaded) worlds.setLevelData(levelId, data);
}

void SavedWorld::setPlayerGameType(int id, int gameType) {
    WorldPlayer* player = find(id);
    if (!player) return;
    player->ownGameType = gameType;
    changeTags(id, [&](CompoundTag& tag) { PlayerTags::setGameType(tag, gameType); });
}

WorldPlayer* SavedWorld::find(int id) {
    std::vector<WorldPlayer>& all = getLoadedPlayers();
    const auto it = std::find_if(all.begin(), all.end(), [&](const WorldPlayer& p) { return p.id == id; });
    return it == all.end() ? nullptr : &*it;
}

template <class Change> void SavedWorld::changeTags(int id, Change change) {
    std::optional<CompoundTag> tag = id == HostId ? data.getLoadedPlayerTag() : guests.read(id);
    if (!tag) return;
    change(*tag);
    if (id == HostId) {
        data.setLoadedPlayerTag(std::move(tag));
        changed();
    } else {
        guests.write(id, *tag);
    }
}
