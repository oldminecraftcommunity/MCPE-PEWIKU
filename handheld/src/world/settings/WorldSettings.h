#pragma once

#include <optional>
#include <string>

#include "../level/rules/WorldRules.h"

// What the pages of a world show and ask to change: a new world, a closed one, or the one that is being played
class WorldSettings
{
public:
    virtual ~WorldSettings() = default;

    virtual std::string getName() const = 0;
    virtual int getGameType() const = 0;
    /// Empty when the host does not tell it: MCPE 0.8.1
    virtual std::optional<int> getDifficulty() const = 0;
    virtual WorldRules getRules() const = 0;

    /// The host may change the world, guests only look. Without the right the calls that change something do nothing
    virtual bool canEdit() const = 0;
    virtual void setGameType(int gameType) = 0;
    virtual void setDifficulty(int difficulty) = 0;
    virtual void setRule(WorldRule rule, bool isOn) = 0;
    virtual void resetRules() = 0;
    /// A line in the chat from [server], only while the world is being played
    virtual void say(const std::string& text) {}

    bool getRule(WorldRule rule) const;
    bool isRuleChanged(WorldRule rule) const;
    int countChangedRules() const;
};
