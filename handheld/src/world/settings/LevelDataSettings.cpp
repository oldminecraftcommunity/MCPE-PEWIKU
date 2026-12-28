#include "LevelDataSettings.h"

#include "../level/storage/LevelData.h"

std::string LevelDataSettings::getName() const {
    return getData().getLevelName();
}

int LevelDataSettings::getGameType() const {
    return getData().getGameType();
}

std::optional<int> LevelDataSettings::getDifficulty() const {
    return getData().getDifficulty();
}

WorldRules LevelDataSettings::getRules() const {
    return getData().getRules();
}

void LevelDataSettings::setGameType(int gameType) {
    getData().setGameType(gameType);
    changed();
}

void LevelDataSettings::setDifficulty(int difficulty) {
    getData().setDifficulty(difficulty);
    changed();
}

void LevelDataSettings::setRule(WorldRule rule, bool isOn) {
    applyRule(rule, isOn);
    changed();
}

void LevelDataSettings::resetRules() {
    for (const WorldRuleInfo& info : WorldRules::getAll())
        if (info.group != WorldRuleGroup::Entry)
            applyRule(info.rule, WorldRules::isUsuallyOn(info.rule, getGameType()));
    changed();
}

void LevelDataSettings::setNotices(NoticeTopic topic, NoticeLevel level) {
    ChatNotices notices = getRules().getNotices();
    notices.set(topic, level);
    getData().setNotices(notices);
    changed();
}

void LevelDataSettings::applyRule(WorldRule rule, bool isOn) {
    getData().setRule(rule, isOn);
}
