#include "WorldSettings.h"

bool WorldSettings::canEditRule(WorldRule rule) const {
    return WorldRules::getInfo(rule).group == WorldRuleGroup::Entry ? canEditEntry() : canEdit();
}

bool WorldSettings::getRule(WorldRule rule) const {
    return getRules().get(rule, getGameType());
}

bool WorldSettings::isRuleChanged(WorldRule rule) const {
    return getRules().isChanged(rule, getGameType());
}

int WorldSettings::countChangedRules() const {
    return getRules().countChanged(getGameType());
}

NoticeLevel WorldSettings::getNotices(NoticeTopic topic) const {
    return getRules().getNotices().get(topic);
}
