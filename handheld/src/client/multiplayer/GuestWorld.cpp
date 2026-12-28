#include "GuestWorld.h"

#include <utility>

#include "../../network/RakNetInstance.h"
#include "../../network/packet/WorldRequestPacket.h"
#include "../../world/entity/player/Player.h"
#include "../../world/level/Level.h"

GuestWorld::GuestWorld(
    Level& level, const Player& self, IRakNetInstance& network, std::string serverName, int maxPlayers
)
    : level(level), self(self), network(network), serverName(std::move(serverName)), maxPlayers(maxPlayers) {}

void GuestWorld::receive(WorldInfo newInfo) {
    LevelData& data = *level.getLevelData();
    data.setGameType(newInfo.gameType);
    WorldRules rules;
    rules.setBits(newInfo.rules, newInfo.gameType);
    // SetTimePacket brings the sky
    rules.set(WorldRule::DayCycle, data.getRule(WorldRule::DayCycle), newInfo.gameType);
    rules.setNotices(newInfo.notices);
    data.setRules(rules);

    for (WorldPlayer& player : newInfo.players)
        player.isSelf = player.id == self.entityId;
    info = std::move(newInfo);
}

std::string GuestWorld::getName() const {
    return info && !info->name.empty() ? info->name : serverName;
}

int GuestWorld::getGameType() const {
    return level.getLevelData()->getGameType();
}

std::optional<int> GuestWorld::getDifficulty() const {
    return knowsDifficulty ? std::optional(level.difficulty) : std::nullopt;
}

WorldRules GuestWorld::getRules() const {
    WorldRules rules = level.getLevelData()->getRules();
    // AdventureSettingsPacket brings these, also from MCPE 0.8.1
    rules.set(WorldRule::PlayerCombat, !level.adventureSettings.noPvP, getGameType());
    rules.set(WorldRule::NameTags, level.adventureSettings.showNameTags, getGameType());
    return rules;
}

bool GuestWorld::knows(WorldRule rule) const {
    return info || rule == WorldRule::PlayerCombat || rule == WorldRule::NameTags || rule == WorldRule::DayCycle;
}

PlayerRole GuestWorld::getOwnRole() const {
    if (info)
        for (const WorldPlayer& player : info->players)
            if (player.isSelf) return player.role;
    return PlayerRole::Guest;
}

bool GuestWorld::canEdit() const {
    return getOwnRole() == PlayerRole::Operator;
}

void GuestWorld::ask(WorldRequest request) {
    if (!canEdit()) return;
    WorldRequestPacket packet(std::move(request));
    network.send(packet);
}

void GuestWorld::setGameType(int gameType) {
    ask({WorldRequest::Kind::SetGameType, 0, gameType});
}

void GuestWorld::setDifficulty(int difficulty) {
    ask({WorldRequest::Kind::SetDifficulty, 0, difficulty});
}

void GuestWorld::setRule(WorldRule rule, bool isOn) {
    ask({WorldRequest::Kind::SetRule, static_cast<int>(rule), isOn});
}

void GuestWorld::resetRules() {
    ask({WorldRequest::Kind::ResetRules});
}

void GuestWorld::say(const std::string& text) {
    ask({WorldRequest::Kind::Say, 0, 0, text});
}

std::vector<WorldPlayer> GuestWorld::getPlayers() const {
    if (info) return info->players;

    std::vector<WorldPlayer> players;
    for (const Player* player : level.players) {
        WorldPlayer& added = players.emplace_back();
        added.id = player->entityId;
        added.name = player->name;
        added.isSelf = player == &self;
    }
    return players;
}

std::vector<WorldPlayer> GuestWorld::getAwayPlayers() const {
    return info ? info->awayPlayers : std::vector<WorldPlayer>();
}

int GuestWorld::getMaxPlayers() const {
    return info ? info->maxPlayers : maxPlayers;
}

std::vector<BannedPlayer> GuestWorld::getBans() const {
    return info ? info->bans : std::vector<BannedPlayer>();
}

bool GuestWorld::can(PlayerAction action, const WorldPlayer& player) const {
    return isAllowed(action, getOwnRole(), player);
}

void GuestWorld::act(PlayerAction action, int id) {
    ask({WorldRequest::Kind::Act, id, static_cast<int>(action)});
}

bool GuestWorld::canSetGameType(const WorldPlayer& player) const {
    return manages(getOwnRole(), player);
}

void GuestWorld::setPlayerGameType(int id, int gameType) {
    ask({WorldRequest::Kind::SetPlayerGameType, id, gameType});
}

void GuestWorld::ban(const std::string& name) {
    ask({WorldRequest::Kind::Ban, 0, 0, name});
}

void GuestWorld::unban(const std::string& name) {
    ask({WorldRequest::Kind::Unban, 0, 0, name});
}
