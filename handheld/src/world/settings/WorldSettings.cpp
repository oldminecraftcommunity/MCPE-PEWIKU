#include "WorldSettings.h"

bool WorldSettings::getRule(WorldRule rule) const {
    return getRules().get(rule, getGameType());
}

bool WorldSettings::isRuleChanged(WorldRule rule) const {
    return getRules().isChanged(rule, getGameType());
}

int WorldSettings::countChangedRules() const {
    return getRules().countChanged(getGameType());
}
