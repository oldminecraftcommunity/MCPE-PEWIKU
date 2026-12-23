#include "ChatText.h"
#include "../SharedConstants.h"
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

std::string ChatText::format(const std::string& playerName, const std::string& text) {
    if (playerName.empty()) return text;
    return '<' + cleanLine(playerName, Player::MAX_NAME_LENGTH) + "> " + text;
}
