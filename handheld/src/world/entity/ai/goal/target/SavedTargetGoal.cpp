#include "SavedTargetGoal.h"

#include "../../../PathfinderMob.h"
#include "../../../../level/Level.h"

SavedTargetGoal::SavedTargetGoal(PathfinderMob* mob, SavedTarget& saved) : super(mob, true), saved(saved), targetId(0) {
    setRequiredControlFlags(Control::MoveControlFlag);
}

bool SavedTargetGoal::canUse() {
    if (saved.isEmpty()) return false;
    Mob* target = saved.find(mob);
    if (target == nullptr && saved.isPlayer()) return false;

    saved = SavedTarget();
    // It need not be seen right away
    if (!canAttack(mob, target, false, false)) return false;
    targetId = target->entityId;
    // Mobs go for each other only out of a grudge, and it lasts out of sight
    mustSee = target->isPlayer();
    return true;
}

// A player is left for a mob that hurt this one, as without a restart
bool SavedTargetGoal::canContinueToUse() {
    Mob* target = mob->getTarget();
    Mob* attacker = mob->getLastHurtByMob();
    if (target != nullptr && target->isPlayer() && attacker != nullptr && attacker != target) return false;
    return super::canContinueToUse();
}

void SavedTargetGoal::start() {
    mob->setTarget(mob->level->getMob(targetId));
    super::start();
}
