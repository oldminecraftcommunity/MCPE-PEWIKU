#include "ChatText.h"
#include <cstdint>
#include "../SharedConstants.h"
#include "../locale/I18n.h"
#include "../util/StringUtils.h"
#include "../world/entity/player/Player.h"

static std::string cleanLine(const std::string& text, int maxLength) {
    std::string line;
    for (size_t pos = 0; pos < text.size();) {
        const size_t begin = pos;
        if (Util::isTextCharacter(Util::utf8Next(text, pos))) line.append(text, begin, pos - begin);
    }
    return Util::utf8Cut(Util::stringTrim(line), maxLength);
}

std::string ChatText::clean(const std::string& text) {
    return cleanLine(text, SharedConstants::MaxChatLength);
}

std::string ChatText::cleanName(const std::string& name) {
    return cleanLine(name, Player::MAX_NAME_LENGTH);
}

std::string ChatText::format(const std::string& playerName, const std::string& text) {
    if (playerName.empty()) return text;
    return '<' + cleanName(playerName) + "> " + text;
}

std::string ChatText::format(const ChatLine& line) {
    switch (line.speaker) {
    case ChatSpeaker::Player: return format(line.name, line.text);
    case ChatSpeaker::Server: return fromServer(line.name.empty() ? line.text : line.name + ": " + line.text);
    case ChatSpeaker::Operator: return getOperatorName(line) + ": " + line.text;
    case ChatSpeaker::Game: break;
    }
    return line.text;
}

std::string ChatText::getOperatorName(const ChatLine& line) {
    return line.name.empty() ? I18n::get("players.operator") : line.name;
}

std::string ChatText::fromServer(const std::string& text) {
    return std::string(ServerName) + ' ' + text;
}

ChatLine ChatText::read(const std::string& playerName, const std::string& text) {
    if (!playerName.empty()) return {ChatSpeaker::Player, cleanName(playerName), text};
    const std::string server = fromServer("");
    if (text.starts_with(server)) return {ChatSpeaker::Server, "", text.substr(server.size())};
    return {ChatSpeaker::Game, "", text};
}

int ChatText::getColorIndex(const std::string& name, int colors) {
    // FNV-1a
    std::uint32_t hash = 2166136261u;
    for (const char c : name)
        hash = (hash ^ static_cast<unsigned char>(c)) * 16777619u;
    return static_cast<int>(hash % static_cast<std::uint32_t>(colors));
}
