#include "SavedWorld.h"

#include <algorithm>
#include <utility>

#include "../entity/player/PlayerTags.h"
#include "../level/storage/LevelStorageSource.h"

SavedWorld::SavedWorld(LevelStorageSource& worlds, const std::string& levelId, int usualDifficulty)
    : worlds(worlds),
      levelId(levelId),
      isLoaded(worlds.getLevelData(levelId, data)),
      access(worlds.getLevelFolder(levelId)),
      guests(worlds.getLevelFolder(levelId)) {
    if (!data.hasDifficulty()) data.setDifficulty(usualDifficulty);
}

std::vector<WorldPlayer>& SavedWorld::getLoadedPlayers() const {
    if (players) return *players;
    players.emplace();
    if (!isLoaded) return *players;

    if (const std::optional<CompoundTag>& tag = data.getLoadedPlayerTag())
        players->push_back(
            {HostId, tag->getString(PlayerTags::Name), PlayerRole::Host, PlayerTags::getGameType(*tag), true}
        );
    for (const int id : guests.getIds()) {
        const std::optional<CompoundTag> tag = guests.read(id);
        if (!tag) continue;
        // The nick of a password does not change, the name of a device does
        std::string name = access.passwords.getNick(id);
        if (name.empty()) name = tag->getString(PlayerTags::Name);
        const PlayerRole role = access.operators.has(name) ? PlayerRole::Operator : PlayerRole::Guest;
        players->push_back({id, name, role, PlayerTags::getGameType(*tag)});
    }
    return *players;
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
    const bool isGuest = player.id != HostId;
    switch (action) {
    case PlayerAction::ClearInventory: return isLoaded;
    case PlayerAction::Ban: return isLoaded && isGuest;
    case PlayerAction::MakeOperator:
        return isLoaded && player.role == PlayerRole::Guest && !player.name.empty() &&
               hasPassword(HostPassword::Operator);
    case PlayerAction::TakeOperator: return isLoaded && player.role == PlayerRole::Operator;
    case PlayerAction::ForgetPassword: return isLoaded && isGuest && access.passwords.hasNick(player.name);
    default: return false;
    }
}

void SavedWorld::act(PlayerAction action, int id) {
    WorldPlayer* player = find(id);
    if (!player || !can(action, *player)) return;

    switch (action) {
    case PlayerAction::ClearInventory:
        changeTags(id, [](CompoundTag& tag) {
            tag.put(PlayerTags::Inventory, ListTag());
            tag.put(PlayerTags::Armor, ListTag());
        });
        break;
    case PlayerAction::Ban: access.bans.add(player->name.empty() ? std::to_string(id) : player->name, id); break;
    case PlayerAction::MakeOperator:
        access.operators.add(player->name);
        player->role = PlayerRole::Operator;
        break;
    case PlayerAction::TakeOperator:
        access.operators.remove(player->name);
        player->role = PlayerRole::Guest;
        break;
    case PlayerAction::ForgetPassword: access.passwords.forget(player->name); break;
    default: break;
    }
}

void SavedWorld::setPlayerGameType(int id, int gameType) {
    WorldPlayer* player = find(id);
    if (!player) return;
    player->ownGameType = gameType;
    changeTags(id, [&](CompoundTag& tag) { PlayerTags::setGameType(tag, gameType); });
}

void SavedWorld::ban(const std::string& name) {
    if (isLoaded) access.bans.add(name);
}

void SavedWorld::unban(const std::string& name) {
    if (isLoaded) access.bans.remove(name);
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
