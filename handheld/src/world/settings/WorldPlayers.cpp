#include "WorldPlayers.h"

bool WorldPlayers::manages(PlayerRole actor, const WorldPlayer& target) {
    return actor != PlayerRole::Guest && (target.isSelf || actor > target.role);
}

bool WorldPlayers::isAllowed(PlayerAction action, PlayerRole actor, const WorldPlayer& target) {
    if (!manages(actor, target)) return false;
    const bool isHost = actor == PlayerRole::Host;
    switch (action) {
    case PlayerAction::ClearInventory: return true;
    case PlayerAction::Kill: return !target.isAway;
    case PlayerAction::Kick: return !target.isSelf && !target.isAway;
    case PlayerAction::Ban: return !target.isSelf && !target.isBanned;
    case PlayerAction::Unban: return target.isBanned;
    case PlayerAction::MakeOperator:
        return isHost && !target.isSelf && !target.isMadeOperator() && !target.isOldClient && !target.name.empty();
    case PlayerAction::TakeOperator: return isHost && target.isMadeOperator();
    case PlayerAction::ForgetPassword: return isHost && !target.isSelf;
    case PlayerAction::Delete: return isHost && !target.isSelf && target.isAway;
    }
    return false;
}
