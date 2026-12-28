#include "SavedGuests.h"

#include <algorithm>
#include <tuple>
#include <utility>

#include "../../util/StringUtils.h"
#include "../entity/player/Player.h"
#include "../entity/player/PlayerTags.h"

SavedGuests::SavedGuests(const std::string& worldFolder, WorldAccess& access, const std::vector<Player*>* playing)
    : access(access), playing(playing), hasFiles(!worldFolder.empty()), storage(worldFolder) {}

void SavedGuests::load() const {
    if (std::exchange(isLoaded, true) || !hasFiles) return;
    savedIds = storage.getIds();
    for (const int characterId : savedIds)
        if (std::optional<Guest> guest = read(characterId)) {
            guest->id = --lastId;
            guests.push_back(std::move(*guest));
        }
}

std::optional<SavedGuests::Guest> SavedGuests::read(int characterId) const {
    const std::optional<CompoundTag> tag = storage.read(characterId);
    if (!tag) return std::nullopt;
    return Guest{0, characterId, tag->getString(PlayerTags::Name), PlayerTags::getGameType(*tag)};
}

void SavedGuests::refresh(int characterId) {
    // The first call of getPlayers() will read it
    if (!isLoaded || !hasFiles) return;
    const auto known = std::find_if(guests.begin(), guests.end(), [&](const Guest& guest) {
        return guest.characterId == characterId;
    });
    const int id = known == guests.end() ? --lastId : known->id;
    if (known != guests.end()) guests.erase(known);
    if (std::optional<Guest> guest = read(characterId)) {
        guest->id = id;
        guests.push_back(std::move(*guest));
    }
}

bool SavedGuests::reload() {
    // The first call of getPlayers() will read them
    if (!isLoaded || !hasFiles) return false;
    const std::vector<int> ids = storage.getIds();
    if (ids == savedIds) return false;

    const std::vector<int> oldIds = std::exchange(savedIds, ids);
    std::erase_if(guests, [&](const Guest& guest) { return !std::ranges::binary_search(ids, guest.characterId); });
    for (const int characterId : ids)
        if (!std::ranges::binary_search(oldIds, characterId)) refresh(characterId);
    return true;
}

std::string SavedGuests::getName(const Guest& guest) const {
    // The nick of a password does not change, the name of a device does
    const std::string nick = access.passwords.getNick(guest.characterId);
    return nick.empty() ? guest.savedName : nick;
}

bool SavedGuests::isPlaying(int characterId) const {
    return playing && std::any_of(playing->begin(), playing->end(), [&](const Player* player) {
               return player->characterId == characterId;
           });
}

std::vector<WorldPlayer> SavedGuests::getPlayers() const {
    load();
    std::vector<WorldPlayer> players;
    for (const Guest& guest : guests) {
        if (isPlaying(guest.characterId)) continue;
        WorldPlayer& player = players.emplace_back();
        player.id = guest.id;
        player.name = getName(guest);
        player.role = access.operators.has(player.name) ? PlayerRole::Operator : PlayerRole::Guest;
        player.ownGameType = guest.ownGameType;
        player.isAway = true;
        player.isBanned = access.bans.has(player.name, guest.characterId);
    }
    // Those without a name are the last ones
    std::ranges::sort(players, {}, [](const WorldPlayer& player) {
        return std::tuple(player.name.empty(), Util::foldCase(player.name), -player.id);
    });
    return players;
}

SavedGuests::Guest* SavedGuests::find(int id) {
    load();
    const auto it = std::find_if(guests.begin(), guests.end(), [&](const Guest& guest) { return guest.id == id; });
    return it == guests.end() || isPlaying(it->characterId) ? nullptr : &*it;
}

void SavedGuests::act(PlayerAction action, int id) {
    const Guest* found = find(id);
    if (!found) return;
    const Guest guest = *found;
    const std::string name = getName(guest);

    switch (action) {
    case PlayerAction::ClearInventory: changeTags(guest, PlayerTags::clearInventory); break;
    case PlayerAction::Ban:
        access.bans.add(name.empty() ? std::to_string(guest.characterId) : name, guest.characterId);
        break;
    case PlayerAction::Unban: access.bans.remove(name, guest.characterId); break;
    case PlayerAction::MakeOperator: access.operators.add(name); break;
    case PlayerAction::TakeOperator: access.operators.remove(name); break;
    case PlayerAction::ForgetPassword: access.passwords.forget(name); break;
    case PlayerAction::Delete: remove(guest); break;
    // Only for those who play
    case PlayerAction::Kill:
    case PlayerAction::Kick: break;
    }
}

bool SavedGuests::isNameShared(const Guest& guest) const {
    const std::string name = Util::foldCase(getName(guest));
    return std::any_of(
               guests.begin(), guests.end(),
               [&](const Guest& other) { return other.id != guest.id && Util::foldCase(getName(other)) == name; }
           ) ||
           (playing && std::any_of(playing->begin(), playing->end(), [&](const Player* player) {
                return Util::foldCase(player->name) == name;
            }));
}

void SavedGuests::remove(const Guest& guest) {
    const std::string name = getName(guest);
    if (access.operators.has(name) && !isNameShared(guest)) access.operators.remove(name);
    access.passwords.removeCharacter(guest.characterId);
    storage.remove(guest.characterId);
    refresh(guest.characterId);
}

void SavedGuests::setGameType(int id, int gameType) {
    Guest* guest = find(id);
    if (!guest) return;
    guest->ownGameType = gameType;
    changeTags(*guest, [&](CompoundTag& tag) { PlayerTags::setGameType(tag, gameType); });
}

void SavedGuests::changeTags(const Guest& guest, const std::function<void(CompoundTag&)>& change) {
    std::optional<CompoundTag> tag = storage.read(guest.characterId);
    if (!tag) return;
    change(*tag);
    storage.write(guest.characterId, *tag);
}
