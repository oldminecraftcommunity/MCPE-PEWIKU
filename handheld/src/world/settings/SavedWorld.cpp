#include "SavedWorld.h"

#include <optional>
#include <utility>

#include "../entity/player/PlayerTags.h"
#include "../level/storage/LevelStorageSource.h"

SavedWorld::SavedWorld(LevelStorageSource& worlds, const std::string& levelId, int usualDifficulty)
    : worlds(worlds),
      levelId(levelId),
      isLoaded(worlds.getLevelData(levelId, data)),
      access(worlds.getLevelFolder(levelId)),
      guests(worlds.getLevelFolder(levelId), access) {
    if (!data.hasDifficulty()) data.setDifficulty(usualDifficulty);
}

std::vector<WorldPlayer> SavedWorld::getPlayers() const {
    if (!isLoaded) return {};
    std::vector<WorldPlayer> players = guests.getPlayers();
    if (const std::optional<CompoundTag>& tag = data.getLoadedPlayerTag()) {
        WorldPlayer host{HostId, tag->getString(PlayerTags::Name), PlayerRole::Host, PlayerTags::getGameType(*tag)};
        host.isSelf = host.isAway = true;
        players.insert(players.begin(), host);
    }
    return players;
}

void SavedWorld::setName(const std::string& name) {
    data.setLevelName(name);
    changed();
}

bool SavedWorld::hasPassword(HostPassword password) const {
    return access.passwords.has(password);
}

void SavedWorld::setPassword(HostPassword password, const std::string& text) {
    if (isLoaded) access.passwords.set(password, text);
}

void SavedWorld::changed() {
    if (isLoaded) worlds.setLevelData(levelId, data);
}

std::vector<BannedPlayer> SavedWorld::getBans() const {
    return access.bans.getPlayers();
}

bool SavedWorld::can(PlayerAction action, const WorldPlayer& player) const {
    return isLoaded && isAllowed(action, PlayerRole::Host, player) && access.isPossible(action, player.name);
}

void SavedWorld::act(PlayerAction action, int id) {
    for (const WorldPlayer& player : getPlayers()) {
        if (player.id != id || !can(action, player)) continue;
        if (id != HostId)
            guests.act(action, id);
        else if (action == PlayerAction::ClearInventory)
            changeHost(PlayerTags::clearInventory);
    }
}

void SavedWorld::setPlayerGameType(int id, int gameType) {
    if (id == HostId)
        changeHost([&](CompoundTag& tag) { PlayerTags::setGameType(tag, gameType); });
    else
        guests.setGameType(id, gameType);
}

void SavedWorld::changeHost(const std::function<void(CompoundTag&)>& change) {
    std::optional<CompoundTag> tag = data.getLoadedPlayerTag();
    if (!tag) return;
    change(*tag);
    data.setLoadedPlayerTag(std::move(tag));
    changed();
}

void SavedWorld::ban(const std::string& name) {
    if (isLoaded) access.bans.add(name);
}

void SavedWorld::unban(const std::string& name) {
    if (isLoaded) access.bans.remove(name);
}
