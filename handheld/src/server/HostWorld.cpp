#include "HostWorld.h"

#include "../network/ChatText.h"
#include "../world/entity/player/Player.h"
#include "../world/level/Level.h"
#include "WorldHost.h"

HostWorld::HostWorld(Level& level, WorldHost& host) : level(level), host(host) {}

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

void HostWorld::setPlayerGameType(int id, int gameType) {
    Player* player = find(id);
    if (!player) return;
    player->ownGameType = gameType == GameType::Undefined ? gameType : LevelSettings::validateGameType(gameType);
    host.updateGameType(*player);
    host.tellGuests();
}
