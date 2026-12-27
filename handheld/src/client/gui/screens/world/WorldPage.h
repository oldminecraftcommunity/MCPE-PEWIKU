#pragma once

#include "WorldRows.h"
#include "../Page.h"

class LinkRow;

// The world that is being played: the host and its operators change it, the others only look
class WorldPage : public Page
{
public:
    WorldPage(PageScreen& screen, WorldSettings& world, WorldPlayers& players);
    void tick() override;

private:
    // The page is built anew when something of it changes
    struct State {
        std::string name;
        PlayerRole role = PlayerRole::Guest;
        // For those who only look
        int gameType = 0, ownGameType = 0;
        std::optional<int> difficulty;
        bool canGivePassword = false;

        bool operator==(const State&) const = default;
    };
    State getState() const;
    void build();
    // The host asks an operator for the password: over this page as well as over the game
    void updateQuestion();
    void addValue(const std::string& nameId, const std::string& value);

    WorldSettings& world;
    WorldPlayers& players;
    State state;
    LinkRow* playersLink = nullptr;
    LinkRow* rulesLink = nullptr;
};
