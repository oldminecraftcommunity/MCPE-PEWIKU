#pragma once

#include <string>

enum class DamageCause;

/// What the chat says about the death of a player, in the language of this game
/// @param attackerType See EntityTypes, 0 for a player or nobody
/// @param attackerNick Of another player, otherwise empty
std::string
describeDeath(DamageCause cause, const std::string& nick, int attackerType, const std::string& attackerNick);
