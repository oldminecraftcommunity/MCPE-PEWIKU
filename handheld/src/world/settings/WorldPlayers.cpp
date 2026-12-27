#include "WorldPlayers.h"

bool WorldPlayers::manages(PlayerRole actor, const WorldPlayer& target) {
    return actor != PlayerRole::Guest && (target.isSelf || actor > target.role);
}

bool WorldPlayers::isAllowed(PlayerAction action, PlayerRole actor, const WorldPlayer& target) {
    if (!manages(actor, target)) return false;
    switch (action) {
    case PlayerAction::ClearInventory:
    case PlayerAction::Kill: return true;
    case PlayerAction::Kick:
    case PlayerAction::Ban: return !target.isSelf;
    case PlayerAction::MakeOperator:
        return actor == PlayerRole::Host && target.role == PlayerRole::Guest && !target.isOldClient;
    case PlayerAction::TakeOperator: return actor == PlayerRole::Host && target.role == PlayerRole::Operator;
    case PlayerAction::ForgetPassword: return actor == PlayerRole::Host && !target.isSelf;
    }
    return false;
}
