#include "HostWorld.h"

#include "../network/ChatText.h"
#include "../world/level/Level.h"
#include "WorldHost.h"

HostWorld::HostWorld(Level& level, WorldHost& host) : level(level), host(host) {}

LevelData& HostWorld::getData() {
    return *level.getLevelData();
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
