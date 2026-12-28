#pragma once

#include "WorldRows.h"
#include "../Page.h"
#include <cstdint>
#include <vector>

class LinkRow;
class ToggleRow;

// The rules of a world: of a new one, a closed one, or the one that is being played
class RulesPage : public Page
{
public:
    RulesPage(PageScreen& screen, WorldSettings& world);
    void tick() override;

private:
    struct Rule {
        WorldRule rule;
        ToggleRow* row;
        FollowedValue<bool> value;
    };
    struct State {
        bool canEdit, canEditEntry;
        std::uint32_t values; // a bit for each rule that is on and can only be read
        ChatNotices notices;  // usual while they can be changed

        bool operator==(const State&) const = default;
    };

    State getState() const;
    void build();
    void addRule(WorldRule rule);
    void addToggle(WorldRule rule, const std::string& name);
    void addNotices();
    void addValue(const std::string& name, const std::string& value);
    void addPassword(HostPassword password);
    void updateLinks();

    WorldSettings& world;
    State state;
    std::vector<Rule> rules;
    LinkRow* serverPassword = nullptr;
    LinkRow* operatorPassword = nullptr;
};
