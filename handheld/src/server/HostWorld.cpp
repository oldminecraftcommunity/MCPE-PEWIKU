#include "HostWorld.h"

#include "../network/ChatText.h"
#include "../util/StringUtils.h"
#include "../world/entity/player/Player.h"
#include "../world/level/Level.h"
#include "WorldHost.h"
#include "access/WorldAccess.h"

HostWorld::HostWorld(Level& level, const std::string& folder, WorldAccess& access, WorldHost& host)
    : level(level), access(access), host(host), guests(folder, access, &level.players) {}

LevelData& HostWorld::getData() {
    return *level.getLevelData();
}

void HostWorld::setGameType(int gameType) {
    getData().setGameType(LevelSettings::validateGameType(gameType));
    for (Player* player : level.players)
        host.updateGameType(*player);
    changed();
}

void HostWorld::setDifficulty(int difficulty) {
    level.setDifficulty(difficulty);
    changed();
}

void HostWorld::applyRule(WorldRule rule, bool isOn) {
    if (rule == WorldRule::DayCycle)
        level.setDayCycle(isOn);
    else
        LevelDataSettings::applyRule(rule, isOn);
    level.updateAdventureSettings();
}

void HostWorld::changed() {
    level.saveLevelData();
    host.tellGuests();
}

void HostWorld::say(const std::string& text) {
    const std::string line = ChatText::clean(text);
    if (!line.empty()) host.sayAsServer(line);
}

bool HostWorld::hasPassword(HostPassword password) const {
    return access.passwords.has(password);
}

void HostWorld::setPassword(HostPassword password, const std::string& text) {
    access.passwords.set(password, text);
}

void HostWorld::tick() {
    if (access.passwords.update()) accessChanged();
}

Player* HostWorld::find(int id) const {
    for (Player* player : level.players)
        if (player->entityId == id) return player;
    return nullptr;
}

std::optional<WorldPlayer> HostWorld::findAway(int id) const {
    for (const WorldPlayer& player : getAwayPlayers())
        if (player.id == id) return player;
    return std::nullopt;
}

WorldPlayer HostWorld::describe(const Player& player, const Actor& actor) const {
    WorldPlayer result = host.describe(player);
    if (actor.role != PlayerRole::Host) result.isSelf = result.id == actor.id;
    return result;
}

std::vector<WorldPlayer> HostWorld::getPlayers() const {
    std::vector<WorldPlayer> players;
    for (const Player* player : level.players)
        players.push_back(host.describe(*player));
    return players;
}

std::vector<WorldPlayer> HostWorld::getAwayPlayers() const {
    return guests.getPlayers();
}

int HostWorld::getMaxPlayers() const {
    return host.getMaxPlayers();
}

std::vector<BannedPlayer> HostWorld::getBans() const {
    return access.bans.getPlayers();
}

bool HostWorld::can(PlayerAction action, const WorldPlayer& player) const {
    return can(action, PlayerRole::Host, player);
}

bool HostWorld::can(PlayerAction action, PlayerRole actor, const WorldPlayer& player) const {
    return isAllowed(action, actor, player) && access.isPossible(action, player.name);
}

void HostWorld::act(PlayerAction action, int id) {
    act(action, id, Actor());
}

void HostWorld::act(PlayerAction action, int id, const Actor& actor) {
    if (Player* player = find(id)) {
        if (can(action, actor.role, describe(*player, actor))) act(action, *player);
        return;
    }
    const std::optional<WorldPlayer> away = findAway(id);
    if (!away || !can(action, actor.role, *away)) return;
    guests.act(action, id);
    // Another guest with the same name or from the same device can be in the game
    accessChanged();
}

void HostWorld::act(PlayerAction action, Player& player) {
    // By value: the player is gone after a kick
    const std::string name = player.name;
    switch (action) {
    case PlayerAction::ClearInventory:
        player.clearItems();
        host.sendInventory(player);
        break;
    case PlayerAction::Kill: player.kill(); break;
    case PlayerAction::Kick: host.disconnect(player, DisconnectReason::Kicked); break;
    case PlayerAction::Ban:
        access.bans.add(name, player.clientId);
        host.disconnect(player, DisconnectReason::Banned);
        break;
    case PlayerAction::MakeOperator:
        access.operators.add(name);
        host.updateOperatorQuestion(player);
        break;
    case PlayerAction::TakeOperator:
        access.operators.remove(name);
        host.updateOperatorQuestion(player);
        break;
    case PlayerAction::ForgetPassword: access.passwords.forget(name); break;
    // Only for those who are away
    case PlayerAction::Unban:
    case PlayerAction::Delete: break;
    }
    host.tellGuests();
}

bool HostWorld::canSetGameType(const WorldPlayer& player) const {
    return manages(PlayerRole::Host, player);
}

void HostWorld::setPlayerGameType(int id, int gameType) {
    setPlayerGameType(id, gameType, Actor());
}

void HostWorld::setPlayerGameType(int id, int gameType, const Actor& actor) {
    if (gameType != GameType::Undefined) gameType = LevelSettings::validateGameType(gameType);
    if (Player* player = find(id)) {
        if (!manages(actor.role, describe(*player, actor))) return;
        player->ownGameType = gameType;
        host.updateGameType(*player);
    } else {
        const std::optional<WorldPlayer> away = findAway(id);
        if (!away || !manages(actor.role, *away)) return;
        guests.setGameType(id, gameType);
    }
    host.tellGuests();
}

void HostWorld::ban(const std::string& name) {
    ban(name, Actor());
}

void HostWorld::ban(const std::string& name, const Actor& actor) {
    const std::string nick = ChatText::cleanName(name);
    if (nick.empty()) return;

    const std::string folded = Util::foldCase(nick);
    for (const Player* player : level.players)
        if (Util::foldCase(player->name) == folded) return act(PlayerAction::Ban, player->entityId, actor);
    // An operator cannot reach the others while they are away either
    if (actor.role != PlayerRole::Host && access.operators.has(nick)) return;
    access.bans.add(nick);
    host.tellGuests();
}

void HostWorld::unban(const std::string& name) {
    access.bans.remove(name);
    host.tellGuests();
}

WorldInfo HostWorld::getInfoFor(const Player& guest) const {
    WorldInfo info;
    info.name = host.getServerName();
    info.gameType = getGameType();
    info.rules = getRules().getBits(info.gameType);
    info.notices = getRules().getNotices();
    info.maxPlayers = getMaxPlayers();
    info.players = getPlayers();
    for (WorldPlayer& player : info.players)
        if (player.id != guest.entityId) player.needsPassword = false;
    if (host.describe(guest).role == PlayerRole::Operator) {
        info.awayPlayers = getAwayPlayers();
        info.bans = getBans();
    }
    return info;
}

void HostWorld::carryOut(const WorldRequest& request, const Player& from) {
    const Actor actor{host.describe(from).role, from.entityId};
    if (actor.role != PlayerRole::Operator) return;

    switch (request.kind) {
    case WorldRequest::Kind::SetGameType: return setGameType(request.value);
    case WorldRequest::Kind::SetDifficulty: return setDifficulty(request.value);
    case WorldRequest::Kind::SetRule: {
        if (request.id < 0 || request.id >= WorldRules::Count) return;
        const auto rule = static_cast<WorldRule>(request.id);
        // Who may enter is up to the host alone
        if (WorldRules::getInfo(rule).group != WorldRuleGroup::Entry) setRule(rule, request.value != 0);
        return;
    }
    case WorldRequest::Kind::ResetRules: return resetRules();
    case WorldRequest::Kind::SetPlayerGameType: return setPlayerGameType(request.id, request.value, actor);
    case WorldRequest::Kind::Act: return act(static_cast<PlayerAction>(request.value), request.id, actor);
    case WorldRequest::Kind::Ban: return ban(request.text, actor);
    case WorldRequest::Kind::Unban: return unban(request.text);
    case WorldRequest::Kind::Say: return say(request.text);
    }
}

void HostWorld::guestLeaves(const Player& player) {
    guests.refresh(player.characterId);
}

void HostWorld::reload() {
    const bool areGuestsNew = guests.reload();
    if (access.reload())
        accessChanged();
    else if (areGuestsNew)
        host.tellGuests();
}

void HostWorld::accessChanged() {
    const PlayerList players = level.players;
    for (Player* player : players)
        checkAccess(*player);
    host.tellGuests();
}

void HostWorld::checkAccess(Player& player) {
    if (host.describe(player).role == PlayerRole::Host) return;
    if (access.bans.has(player.name, player.clientId))
        host.disconnect(player, DisconnectReason::Banned);
    else
        host.updateOperatorQuestion(player);
}
