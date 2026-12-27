#pragma once

#include <string>

enum class ChatSpeaker { Player, Game, Server };

struct ChatLine {
    ChatSpeaker speaker = ChatSpeaker::Game;
    // Only of a player
    std::string name;
    std::string text;
};

// What the host does with the chat text of a player before the others see it
namespace ChatText {

/// @return One line without control characters, formatting codes and broken bytes, at most
/// SharedConstants::MaxChatLength characters. Empty when nothing is left
std::string clean(const std::string& text);

/// @return The name of a guest as the others see it: also one line, at most Player::MAX_NAME_LENGTH characters
std::string cleanName(const std::string& name);

/// @return The line that all players see. Without a name it is the text
std::string format(const std::string& playerName, const std::string& text);
std::string format(const ChatLine& line);

/// Who speaks when the host writes in the name of the server. No guest may have such a name
constexpr const char* ServerName = "[server]";

/// The text as MCPE 0.8.1 can show it: a message without a player
std::string fromServer(const std::string& text);
/// @param playerName, text The fields of MessagePacket
ChatLine read(const std::string& playerName, const std::string& text);

/// A color for the name out of so many, the same one in every game
int getColorIndex(const std::string& name, int colors);

} // namespace ChatText
