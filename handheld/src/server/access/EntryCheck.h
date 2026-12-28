#pragma once

#include <optional>
#include <string>
#include <vector>

#include "../../network/DisconnectReason.h"
#include "../../network/password/PasswordQuestion.h"
#include "WorldAccess.h"

class WorldRules;

// The way of one guest into the world: the bans, then the passwords one after another
class EntryCheck
{
public:
    struct Visitor {
        std::string name;
        // The number of the device, 0 if it is not known
        int clientId = 0;
        // Can ask its player for a password
        bool canAnswer = false;
    };

    enum class State { Asking, Passed, Refused };

    static constexpr int MaxTries = 5;

    /// @param hostName The nick of the player who opened the world, empty on a dedicated server
    EntryCheck(WorldAccess& access, const WorldRules& rules, const std::string& hostName, const Visitor& visitor);
    /// The password of an operator, for a guest who is already in the game
    EntryCheck(WorldAccess& access, const Visitor& visitor);

    State getState() const { return state; }
    /// While asking
    const PasswordQuestion& getQuestion() const { return question; }
    /// The password was changed or removed since then
    bool isOutdated() const;
    void answer(const PasswordAnswer& answer);
    /// When refused
    DisconnectReason getReason() const { return reason; }

    /// When passed. Names the file of the guest in the world
    int getCharacterId() const;
    /// Of the password of operators, when the guest has given it
    const std::optional<PasswordMark::Salt>& getOperatorSalt() const { return operatorSalt; }

private:
    void begin(const WorldRules& rules, const std::string& hostName);
    void refuse(DisconnectReason reason);
    void askNext();
    const PasswordMark* getMark(PasswordLock lock) const;
    int chooseCharacter() const;

    WorldAccess& access;
    const Visitor visitor;
    State state = State::Asking;
    DisconnectReason reason = DisconnectReason::OldClient;

    // Still to open, the first one is being asked
    std::vector<PasswordLock> locks;
    PasswordQuestion question;
    int wrongTries = 0;
    bool ownsNick = false;
    std::optional<PasswordMark::Salt> operatorSalt;
};
