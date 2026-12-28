#include "NoticeAudience.h"

#include <optional>

namespace {

using Kind = WorldNotice::Kind;

NoticeTopic getTopic(Kind kind) {
    switch (kind) {
    case Kind::GameType:
    case Kind::Difficulty:
    case Kind::Rule:
    case Kind::RulesReset:
    case Kind::OperatorMade:
    case Kind::OperatorTaken: return NoticeTopic::World;
    default: return NoticeTopic::Players;
    }
}

// From here on the other guests hear of it too
std::optional<NoticeLevel> getLevelForGuests(Kind kind) {
    switch (kind) {
    // Most players change their own mode, so the author would be known
    case Kind::PlayerGameType: return NoticeLevel::Named;
    case Kind::ItemsCleared:
    case Kind::Killed: return std::nullopt;
    default: return NoticeLevel::Anonymous;
    }
}

} // namespace

NoticeView NoticeAudience::getView(Kind kind, const ChatNotices& notices, PlayerRole reader, bool isAbout) {
    const bool isOperator = reader != PlayerRole::Guest;
    if (kind == Kind::Said) return isOperator ? NoticeView::WithAuthor : NoticeView::WithoutAuthor;

    const NoticeLevel level = notices.get(getTopic(kind));
    const std::optional<NoticeLevel> forGuests = getLevelForGuests(kind);
    const bool isTold = isOperator ? level != NoticeLevel::Nobody : forGuests && level >= *forGuests;
    if (!isTold && !isAbout) return NoticeView::Hidden;
    return isOperator || level == NoticeLevel::Named ? NoticeView::WithAuthor : NoticeView::WithoutAuthor;
}
