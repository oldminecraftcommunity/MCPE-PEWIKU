#pragma once

#include <optional>
#include <string>

#include "BanList.h"
#include "OperatorList.h"
#include "PasswordBook.h"

// Who may enter a world and who may manage it. The files lie in the folder of the world, and those of a dedicated
// server next to server.properties
class WorldAccess
{
public:
    /// @param folder Empty for a world without files: nothing is kept after the game
    explicit WorldAccess(const std::string& folder, int passwordIterations = PasswordMark::UsualIterations)
        : bans(folder), operators(folder), passwords(folder, passwordIterations) {}

    /// Takes the changes that were made by hand
    /// @return False when there are none
    bool reload() {
        const bool areChanged[] = {bans.reload(), operators.reload(), passwords.reload()};
        return areChanged[0] || areChanged[1] || areChanged[2];
    }

    /// Nobody is an operator until there is a password for them
    bool isOperator(const std::string& name) const {
        return operators.has(name) && passwords.has(HostPassword::Operator);
    }
    /// @param givenSalt Of the password that a guest has given, see EntryCheck::getOperatorSalt()
    /// @return False when the host has changed the password since then
    bool isOperatorPassword(const std::optional<PasswordMark::Salt>& givenSalt) const {
        const PasswordMark* mark = passwords.get(HostPassword::Operator);
        return mark && givenSalt == mark->salt;
    }

    BanList bans;
    OperatorList operators;
    PasswordBook passwords;
};
