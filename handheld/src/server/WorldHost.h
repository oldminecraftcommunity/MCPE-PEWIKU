#pragma once

#include <string>
#include <vector>

#include "../network/DisconnectReason.h"
#include "../network/WorldNotice.h"
#include "../world/settings/WorldPlayers.h"

class Player;

// The game that a HostWorld runs in, on its side of the network
class WorldHost
{
public:
    virtual ~WorldHost() = default;

    /// As the guests find it in their lists
    virtual std::string getServerName() const = 0;
    virtual int getMaxPlayers() const = 0;
    /// The one of this game is isSelf
    virtual WorldPlayer describe(const Player& player) const = 0;

    /// The player has to switch to Player::getGameType()
    virtual void updateGameType(Player& player) = 0;
    virtual void sendInventory(Player& player) = 0;
    /// The others are not told
    virtual void disconnect(Player& player, DisconnectReason reason) = 0;
    /// The list of operators or their password may have changed: asks the player for it, also after the old one was
    /// right, or takes the question back
    virtual void updateOperatorQuestion(Player& player) = 0;

    /// Everyone who has the chat, also while entering. Null is the window of a dedicated server
    virtual std::vector<const Player*> getReaders() const = 0;
    virtual void tell(const Player* reader, const ChatLine& line) = 0;
    virtual void tell(const Player* reader, const WorldNotice& notice) = 0;

    /// The world or its players have changed
    virtual void tellGuests() = 0;
};
