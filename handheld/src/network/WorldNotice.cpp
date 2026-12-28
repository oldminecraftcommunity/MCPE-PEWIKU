#include "WorldNotice.h"

#include <utility>

#include "../locale/I18n.h"
#include "../world/Difficulty.h"
#include "../world/entity/DamageSource.h"
#include "../world/level/LevelSettings.h"
#include "../world/level/rules/WorldRules.h"
#include "DeathMessage.h"

namespace {

// They stand where the nicks will be
const std::string NickPlace = "\1";
const std::string KillerPlace = "\2";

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
    case Kind::Joined: return I18n::format("multiplayer.player.joined", {NickPlace});
    case Kind::Left: return I18n::format("multiplayer.player.left", {NickPlace});
    case Kind::Died: {
        const std::string killer = notice.text.empty() ? "" : KillerPlace;
        return describeDeath(static_cast<DamageCause>(notice.value), NickPlace, notice.id, killer);
    }
    case Kind::Said: break;
    }
    return "";
}

bool hasAuthor(const WorldNotice& notice) {
    switch (notice.kind) {
    // Only the host does it
    case WorldNotice::Kind::OperatorMade:
    case WorldNotice::Kind::OperatorTaken:
    // Nobody has ordered it
    case WorldNotice::Kind::Joined:
    case WorldNotice::Kind::Left:
    case WorldNotice::Kind::Died: return false;
    // Whoever changes the own mode is in the text
    default: return notice.player.empty() || notice.author != notice.player;
    }
}

void putNicks(ChatLine& line, const WorldNotice& notice) {
    const std::string text = std::exchange(line.text, "");
    for (const char letter : text) {
        if (letter != NickPlace[0] && letter != KillerPlace[0]) {
            line.text += letter;
            continue;
        }
        const std::string& nick = letter == NickPlace[0] ? notice.player : notice.text;
        const std::string shown = nick.empty() ? "?" : nick;
        line.nicks.push_back({line.text.size(), shown.size()});
        line.text += shown;
    }
}

} // namespace

ChatLine WorldNotice::toChatLine() const {
    if (kind == Kind::Said) return {ChatSpeaker::Server, author == ChatText::ServerName ? "" : author, text, {}, isOwn};

    ChatLine line{ChatSpeaker::Game, "", describe(*this)};
    line.isOwn = isOwn;
    if (hasAuthor(*this)) {
        line.speaker = ChatSpeaker::Operator;
        line.name = author;
        line.text = I18n::lowerFirstLetter(line.text);
    }
    putNicks(line, *this);
    return line;
}
