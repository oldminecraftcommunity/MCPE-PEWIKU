#pragma once

#include <string>

// Why the host does not want a guest. The numbers go over the network, only to Pewiku
enum class DisconnectReason : unsigned char {
    // Cannot do what the host asks for. MCPE 0.8.1 is told this for every reason: it has no other words
    OldClient,
    Kicked,
    Banned,
    WrongPassword,
    NameTaken,
};

/// In the language of this game
std::string describe(DisconnectReason reason);
