#pragma once

#include <string>

// What the host does with the chat text of a player before the others see it
namespace ChatText {

/// @return One line without control characters, formatting codes and broken bytes, at most
/// SharedConstants::MaxChatLength characters. Empty when nothing is left
std::string clean(const std::string& text);

/// @return The line that all players see. Without a name it is the text
std::string format(const std::string& playerName, const std::string& text);

} // namespace ChatText
