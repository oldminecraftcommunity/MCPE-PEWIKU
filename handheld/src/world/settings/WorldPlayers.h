#pragma once

#include <chrono>
#include <string>
#include <vector>

#include "../level/LevelSettings.h"

enum class PlayerRole : unsigned char { Guest, Operator, Host };

struct WorldPlayer {
    // For the calls of WorldPlayers. Negative for a guest that the world has only saved
    int id = 0;
    // Empty when a guest was saved by an older version
    std::string name;
    PlayerRole role = PlayerRole::Guest;
    // Undefined: plays in the mode of the world
    int ownGameType = GameType::Undefined;
    // The one who looks at the list
    bool isSelf = false;
    // MCPE 0.8.1 cannot switch the mode: the new one comes when this guest enters again
    bool isOldClient = false;
    // The host has made this guest an operator, the rights come with the password. Only the host and this guest know
    bool needsPassword = false;
    // Saved, but not in the game
    bool isAway = false;
    bool isBanned = false;

    /// By the will of the host, with the password or still without it
    bool isMadeOperator() const { return role == PlayerRole::Operator || needsPassword; }

    bool operator==(const WorldPlayer&) const = default;
};

struct BannedPlayer {
    std::string name;
    // Not ok() when a line of bans.txt was written by hand
    std::chrono::year_month_day date = {};

    bool operator==(const BannedPlayer&) const = default;
};

enum class PlayerAction : unsigned char {
    ClearInventory,
    Kill,
    Kick,
    Ban,
    MakeOperator,
    TakeOperator,
    // The next one who enters under this nick makes up a new password and gets the same character
    ForgetPassword,
    Unban,
    // The character, its password and the rights of an operator. A ban stays
    Delete,
};

// The players of a world as its pages show them: of a closed one, or of the one that is being played
class WorldPlayers
{
public:
    virtual ~WorldPlayers() = default;

    /// Everyone who is in the game, or all the players of a closed world
    virtual std::vector<WorldPlayer> getPlayers() const = 0;
    /// The guests who have left the world that is being played. Only for those who manage the players
    virtual std::vector<WorldPlayer> getAwayPlayers() const = 0;
    /// Together with the host, 0 for a closed world
    virtual int getMaxPlayers() const = 0;
    /// Only for those who may lift a ban
    virtual std::vector<BannedPlayer> getBans() const = 0;

    /// Whether bans can be changed
    virtual bool canBan() const = 0;
    virtual bool can(PlayerAction action, const WorldPlayer& player) const = 0;
    /// Does nothing without the right, like the others below
    virtual void act(PlayerAction action, int id) = 0;
    virtual bool canSetGameType(const WorldPlayer& player) const = 0;
    /// Undefined for the mode of the world
    virtual void setPlayerGameType(int id, int gameType) = 0;
    virtual void ban(const std::string& name) = 0;
    virtual void unban(const std::string& name) = 0;

    /// Everyone manages himself and those who are below, a guest nobody
    static bool isAllowed(PlayerAction action, PlayerRole actor, const WorldPlayer& target);
    static bool manages(PlayerRole actor, const WorldPlayer& target);
};
