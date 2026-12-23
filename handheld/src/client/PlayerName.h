#pragma once

#include <span>
#include <string>
#include <string_view>

class Random;

// Names of new players: two words and a number, such as BraveOtter27. Servers for MCPE 0.8.1 keep a player
// by the name and take 3 to 16 letters, digits or underscores
namespace PlayerName {

std::span<const std::string_view> adjectives();
std::span<const std::string_view> nouns();

std::string random(Random& random);
std::string random();

} // namespace PlayerName
