#pragma once

#include <optional>
#include <string>

#include "../level/rules/WorldRules.h"

// The passwords that the host sets. Each player makes up the one of its nick
enum class HostPassword { Server, Operator };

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
    /// A guest of MCPE 0.8.1 knows only some of the rules
    virtual bool knows(WorldRule rule) const { return true; }

    /// The host and its operators may change the world, other guests only look. Without the right the calls that
    /// change something do nothing
    virtual bool canEdit() const = 0;
    virtual void setGameType(int gameType) = 0;
    virtual void setDifficulty(int difficulty) = 0;
    virtual void setRule(WorldRule rule, bool isOn) = 0;
    /// What only the host changes stays: a reset must not open a world to everyone
    virtual void resetRules() = 0;
    /// A line in the chat from [server], only while the world is being played
    virtual void say(const std::string& text) {}

    /// The passwords, the rules of WorldRuleGroup::Entry and the notices, only for the host
    virtual bool canEditEntry() const { return false; }
    virtual void setNotices(NoticeTopic topic, NoticeLevel level) {}
    virtual bool hasPassword(HostPassword password) const { return false; }
    /// An empty text removes the password. WorldRule::ServerPassword does nothing until there is one, and nobody can
    /// be an operator
    virtual void setPassword(HostPassword password, const std::string& text) {}

    bool canEditRule(WorldRule rule) const;
    bool getRule(WorldRule rule) const;
    bool isRuleChanged(WorldRule rule) const;
    int countChangedRules() const;
    NoticeLevel getNotices(NoticeTopic topic) const;
};
