#pragma once

#include "../network/WorldNotice.h"
#include "../world/level/rules/ChatNotices.h"
#include "../world/settings/WorldPlayers.h"

enum class NoticeView { Hidden, WithoutAuthor, WithAuthor };

namespace NoticeAudience {
/// What a player reads in the chat about a change. Operators and the host always see the author
/// @param isAbout The reader is the player whom the change is about: this one hears of it on every level
NoticeView getView(WorldNotice::Kind kind, const ChatNotices& notices, PlayerRole reader, bool isAbout);
} // namespace NoticeAudience
