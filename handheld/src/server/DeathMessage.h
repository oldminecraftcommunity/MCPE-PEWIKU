#pragma once

#include <string>

class DamageSource;
class Player;

/// What the chat says about the death of a player, in the language of this game
std::string describeDeath(Player& player, const DamageSource& source);
