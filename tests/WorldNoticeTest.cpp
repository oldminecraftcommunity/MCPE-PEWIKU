#include <doctest/doctest.h>

#include <string>

#include "NoticeLanguage.h"
#include "network/ChatText.h"
#include "network/WorldNotice.h"
#include "server/NoticeAudience.h"
#include "world/Difficulty.h"
#include "world/level/LevelSettings.h"
#include "world/level/rules/WorldRules.h"

using Kind = WorldNotice::Kind;

namespace {

std::string format(const WorldNotice& notice) {
    return ChatText::format(notice.toChatLine());
}

WorldNotice by(const std::string& author, WorldNotice notice) {
    notice.author = author;
    return notice;
}

WorldNotice toReader(WorldNotice notice) {
    notice.isAboutReader = true;
    return notice;
}

// For an operator, another guest and the guest whom it is about: with the author, anonymous or nothing
std::string getViews(Kind kind, NoticeLevel level) {
    ChatNotices notices;
    notices.set(NoticeTopic::World, level);
    notices.set(NoticeTopic::Players, level);
    const auto view = [&](PlayerRole reader, bool isAbout) {
        switch (NoticeAudience::getView(kind, notices, reader, isAbout)) {
        case NoticeView::WithAuthor: return 'N';
        case NoticeView::WithoutAuthor: return 'a';
        case NoticeView::Hidden: break;
        }
        return '-';
    };
    return {view(PlayerRole::Operator, false), view(PlayerRole::Guest, false), view(PlayerRole::Guest, true)};
}

} // namespace

TEST_CASE("A notice says who has done what") {
    loadNoticeLanguage();
    const WorldNotice rule{Kind::Rule, "", static_cast<int>(WorldRule::PlayerCombat), 0};
    CHECK(format(by("Steve", rule)) == "Steve: combat - no");
    CHECK(format(rule) == "Operator: combat - no");
    CHECK(format(by(ChatText::ServerName, rule)) == "[server]: combat - no");
    CHECK(format(by("Steve", {Kind::Difficulty, "", 0, Difficulty::HARD})) == "Steve: difficulty - hard");
    CHECK(format({Kind::GameType, "", 0, GameType::Creative}) == "Operator: world mode - creative");
    CHECK(format({Kind::RulesReset}) == "Operator: usual rules");

    const WorldNotice mode{Kind::PlayerGameType, "Alex", 0, GameType::Survival};
    CHECK(format(by("Steve", mode)) == "Steve: mode of Alex - survival");
    CHECK(format(toReader(mode)) == "Operator: your mode - survival");
    CHECK(format(toReader({Kind::ItemsCleared, "Alex"})) == "Operator: your items cleared");
    CHECK(format({Kind::Banned, "Alex"}) == "Operator: Alex banned");
    // An older version did not save the name
    CHECK(format({Kind::Banned}) == "Operator: ? banned");

    // Without an author: it is the player itself, or only the host can do it
    CHECK(format(by("Alex", mode)) == "Mode of Alex - survival");
    CHECK(format(by("Steve", {Kind::OperatorMade, "Alex"})) == "Alex is an operator");
    CHECK(format(toReader({Kind::OperatorTaken, "Alex"})) == "You are no operator");

    WorldNotice said{Kind::Said};
    said.text = "Hi";
    CHECK(format(said) == "[server] Hi");
    CHECK(format(by("Steve", said)) == "[server] Steve: Hi");
    CHECK(format(by(ChatText::ServerName, said)) == "[server] Hi");

    // From a newer version
    CHECK(WorldNotice{static_cast<Kind>(200)}.toChatLine().text.empty());
    CHECK(WorldNotice{Kind::Rule, "", 200}.toChatLine().text.empty());

    loadNoticeLanguage("de_DE");
    CHECK(format(by("Steve", rule)) == "Steve: Combat - no");
    loadNoticeLanguage();
}

TEST_CASE("A notice knows where the nick stands") {
    loadNoticeLanguage();
    const auto getNick = [](const WorldNotice& notice) {
        const ChatLine line = notice.toChatLine();
        return line.text.substr(line.nick.start, line.nick.length);
    };
    CHECK(getNick({Kind::Kicked, "Alex"}) == "Alex");
    CHECK(getNick({Kind::PlayerGameType, "of", 0, GameType::Creative}) == "of");
    CHECK(WorldNotice{Kind::PlayerGameType, "of", 0, GameType::Creative}.toChatLine().nick.start == 8);
    CHECK(getNick(toReader({Kind::Killed, "Alex"})).empty());
    CHECK(getNick({Kind::RulesReset}).empty());
}

TEST_CASE("Who reads a notice") {
    using enum NoticeLevel;
    // Changes of the world have no level of operators, there it stays the usual one
    for (const Kind kind : {Kind::GameType, Kind::Difficulty, Kind::Rule, Kind::RulesReset, Kind::OperatorMade}) {
        CHECK(getViews(kind, Nobody) == "--a");
        CHECK(getViews(kind, Operators) == "NNN");
        CHECK(getViews(kind, Anonymous) == "Naa");
        CHECK(getViews(kind, Named) == "NNN");
    }
    for (const Kind kind : {Kind::Kicked, Kind::Banned, Kind::Unbanned}) {
        CHECK(getViews(kind, Nobody) == "--a");
        CHECK(getViews(kind, Operators) == "N-a");
        CHECK(getViews(kind, Anonymous) == "Naa");
        CHECK(getViews(kind, Named) == "NNN");
    }
    CHECK(getViews(Kind::PlayerGameType, Nobody) == "--a");
    CHECK(getViews(Kind::PlayerGameType, Operators) == "N-a");
    CHECK(getViews(Kind::PlayerGameType, Anonymous) == "N-a");
    CHECK(getViews(Kind::PlayerGameType, Named) == "NNN");
    for (const Kind kind : {Kind::ItemsCleared, Kind::Killed}) {
        CHECK(getViews(kind, Nobody) == "--a");
        CHECK(getViews(kind, Operators) == "N-a");
        CHECK(getViews(kind, Anonymous) == "N-a");
        CHECK(getViews(kind, Named) == "N-N");
    }
    for (const NoticeLevel level : {Nobody, Named})
        CHECK(getViews(Kind::Said, level) == "Naa");
}
