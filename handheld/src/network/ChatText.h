#pragma once

#include <cstddef>
#include <string>
#include <vector>

enum class ChatSpeaker {
    Player,
    Game,
    Server,
    // The game tells what the host or an operator has done
    Operator,
};

struct ChatLine {
    // In the text, in bytes
    struct Nick {
        std::size_t start = 0, length = 0;
    };

    ChatSpeaker speaker = ChatSpeaker::Game;
    // The one who speaks, has written as the server or has done it. Empty when the reader may not know that
    std::string name;
    std::string text;
    // Of the players whom the text of the game is about, from left to right
    std::vector<Nick> nicks = {};
    // The reader has done it
    bool isOwn = false;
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

/// The one who has done it, or "Operator" without a name
std::string getOperatorName(const ChatLine& line);

/// The text as MCPE 0.8.1 can show it: a message without a player
std::string fromServer(const std::string& text);
/// @param playerName, text The fields of MessagePacket
ChatLine read(const std::string& playerName, const std::string& text);

/// A color for the name out of so many, the same one in every game
int getColorIndex(const std::string& name, int colors);

} // namespace ChatText
