#pragma once

#include "../Page.h"
#include "../../../../world/settings/WorldPlayers.h"
#include "../../../../world/settings/WorldSettings.h"
#include <optional>
#include <string>
#include <vector>

class FoldingGroup;
class TextField;

// The players of a world and those who are banned: of a closed one, or of the one that is being played. There the one who
// manages the others sees apart those who are away.
class PlayersPage : public Page
{
public:
    /// @param opened The player whose card is open at first
    PlayersPage(
        PageScreen& screen, WorldSettings& world, WorldPlayers& players, std::optional<int> opened = std::nullopt
    );
    void tick() override;

    /// Whether the one who looks can do something with this player
    static bool manages(const WorldPlayers& players, const WorldPlayer& player);

private:
    struct Lists {
        std::vector<WorldPlayer> players, away;
        std::vector<BannedPlayer> bans;

        bool operator==(const Lists& other) const = default;
    };

    Lists getLists() const;
    void build();
    void addPlayer(const WorldPlayer& player, bool isManaged);
    void addBans();
    void act(PlayerAction action, const WorldPlayer& player);

    WorldSettings& world;
    WorldPlayers& players;
    const bool isPlayed; // the world is open
    Lists shown;

    struct Card {
        int id;
        FoldingGroup* group;
    };
    std::vector<Card> cards;
    TextField* bannedName = nullptr;
    std::optional<int> opened;
    // After a change that this side has asked for: a switch can stand in a place that the world does not agree with
    bool isStale = false;
    bool scrollsToOpened;
};
