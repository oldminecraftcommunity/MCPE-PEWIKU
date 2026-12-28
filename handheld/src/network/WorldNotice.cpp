#include "WorldNotice.h"

#include <cstddef>

#include "../locale/I18n.h"
#include "../world/Difficulty.h"
#include "../world/level/LevelSettings.h"
#include "../world/level/rules/WorldRules.h"

namespace {

// Stands where the nick will be
const std::string NickPlace = "\1";

std::string getGameType(int gameType) {
    return I18n::get(gameType == GameType::Creative ? "players.value.creative" : "players.value.survival");
}

std::string describe(const WorldNotice& notice) {
    using Kind = WorldNotice::Kind;
    const auto withValue = [](const std::string& name, const std::string& value) {
        return name + " - " + I18n::lowerFirstLetter(value);
    };
    const auto ofPlayer = [&](const std::string& id) {
        return notice.isAboutReader ? I18n::get("notice.you." + id) : I18n::format("notice." + id, {NickPlace});
    };
    switch (notice.kind) {
    case Kind::GameType: return withValue(I18n::get("notice.gameType"), getGameType(notice.value));
    case Kind::Difficulty:
        return withValue(I18n::get("options.difficulty"), I18n::get(Difficulty::getTextId(notice.value)));
    case Kind::Rule: {
        if (notice.id < 0 || notice.id >= WorldRules::Count) return "";
        const std::string name = I18n::get(std::string("gamerule.") + WorldRules::getAll()[notice.id].key);
        return withValue(name, I18n::get(notice.value ? "gamerules.yes" : "gamerules.no"));
    }
    case Kind::RulesReset: return I18n::get("notice.rulesReset");
    case Kind::OperatorMade: return ofPlayer("operatorMade");
    case Kind::OperatorTaken: return ofPlayer("operatorTaken");
    case Kind::PlayerGameType: {
        const bool isOwnMode = notice.isAboutReader;
        const std::string name =
            isOwnMode ? I18n::get("worldScreen.ownGameMode") : I18n::format("notice.playerMode", {NickPlace});
        return withValue(name, getGameType(notice.value));
    }
    case Kind::ItemsCleared: return ofPlayer("itemsCleared");
    case Kind::Killed: return ofPlayer("killed");
    case Kind::Kicked: return I18n::format("notice.kicked", {NickPlace});
    case Kind::Banned: return I18n::format("notice.banned", {NickPlace});
    case Kind::Unbanned: return I18n::format("notice.unbanned", {NickPlace});
    case Kind::Said: break;
    }
    return "";
}

} // namespace

ChatLine WorldNotice::toChatLine() const {
    if (kind == Kind::Said) return {ChatSpeaker::Server, author == ChatText::ServerName ? "" : author, text, {}, isOwn};

    // Only the host makes operators, and whoever changes the own mode is in the text
    const bool hasAuthor =
        kind != Kind::OperatorMade && kind != Kind::OperatorTaken && (player.empty() || author != player);
    ChatLine line{hasAuthor ? ChatSpeaker::Operator : ChatSpeaker::Game, hasAuthor ? author : "", describe(*this)};
    line.isOwn = isOwn;
    if (hasAuthor) line.text = I18n::lowerFirstLetter(line.text);
    if (const std::size_t place = line.text.find(NickPlace); place != std::string::npos) {
        const std::string nick = player.empty() ? "?" : player;
        line.text.replace(place, NickPlace.size(), nick);
        line.nick = {place, nick.size()};
    }
    return line;
}
