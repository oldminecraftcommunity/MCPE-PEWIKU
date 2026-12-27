#include "HostWorld.h"

#include "../network/ChatText.h"
#include "../util/StringUtils.h"
#include "../world/entity/player/Player.h"
#include "../world/level/Level.h"
#include "WorldHost.h"
#include "access/WorldAccess.h"

HostWorld::HostWorld(Level& level, WorldAccess& access, WorldHost& host) : level(level), access(access), host(host) {}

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
    host.tellGuests();
}

Player* HostWorld::find(int id) const {
    for (Player* player : level.players)
        if (player->entityId == id) return player;
    return nullptr;
}

std::vector<WorldPlayer> HostWorld::getPlayers() const {
    std::vector<WorldPlayer> players;
    for (const Player* player : level.players)
        players.push_back(host.describe(*player));
    return players;
}

int HostWorld::getMaxPlayers() const {
    return host.getMaxPlayers();
}

std::vector<BannedPlayer> HostWorld::getBans() const {
    return access.bans.getPlayers();
}

bool HostWorld::can(PlayerAction action, const WorldPlayer& player) const {
    if (!isAllowed(action, PlayerRole::Host, player)) return false;
    if (action == PlayerAction::MakeOperator) return hasPassword(HostPassword::Operator);
    if (action == PlayerAction::ForgetPassword) return access.passwords.hasNick(player.name);
    return true;
}

void HostWorld::act(PlayerAction action, int id) {
    Player* player = find(id);
    if (!player || !can(action, host.describe(*player))) return;

    // By value: the player is gone after a kick
    const std::string name = player->name;
    switch (action) {
    case PlayerAction::ClearInventory:
        player->clearItems();
        host.sendInventory(*player);
        break;
    case PlayerAction::Kill: player->kill(); break;
    case PlayerAction::Kick: host.disconnect(*player, DisconnectReason::Kicked); break;
    case PlayerAction::Ban:
        access.bans.add(name, player->clientId);
        host.disconnect(*player, DisconnectReason::Banned);
        break;
    case PlayerAction::MakeOperator:
        access.operators.add(name);
        host.askOperatorPassword(*player);
        break;
    case PlayerAction::TakeOperator: access.operators.remove(name); break;
    case PlayerAction::ForgetPassword: access.passwords.forget(name); break;
    }
    host.tellGuests();
}

bool HostWorld::canSetGameType(const WorldPlayer& player) const {
    return manages(PlayerRole::Host, player);
}

void HostWorld::setPlayerGameType(int id, int gameType) {
    Player* player = find(id);
    if (!player) return;
    player->ownGameType = gameType == GameType::Undefined ? gameType : LevelSettings::validateGameType(gameType);
    host.updateGameType(*player);
    host.tellGuests();
}

void HostWorld::ban(const std::string& name) {
    const std::string nick = ChatText::cleanName(name);
    if (nick.empty()) return;

    const std::string folded = Util::foldCase(nick);
    for (const Player* player : level.players)
        if (Util::foldCase(player->name) == folded) return act(PlayerAction::Ban, player->entityId);
    access.bans.add(nick);
    host.tellGuests();
}

void HostWorld::unban(const std::string& name) {
    access.bans.remove(name);
    host.tellGuests();
}

void HostWorld::checkAccess(Player& player) {
    const WorldPlayer described = host.describe(player);
    if (described.role != PlayerRole::Host && access.bans.has(player.name, player.clientId))
        host.disconnect(player, DisconnectReason::Banned);
    else if (described.role == PlayerRole::Guest && access.isOperator(player.name))
        host.askOperatorPassword(player);
}
