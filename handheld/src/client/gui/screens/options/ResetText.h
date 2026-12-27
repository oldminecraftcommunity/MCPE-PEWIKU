#pragma once

#include <string>
#include <vector>

// For the question before a reset
namespace ResetText {

/// @param names Of what will change
/// @return "Will change: Distance, Brightness, Animated water, 2 more"
std::string describe(const std::vector<std::string>& names);

} // namespace ResetText
