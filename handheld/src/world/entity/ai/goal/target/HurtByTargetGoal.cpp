#include "HurtByTargetGoal.h"

#include "../../../PathfinderMob.h"
#include "../../../../level/Level.h"

constexpr float AlertRange = 12;

HurtByTargetGoal::HurtByTargetGoal(PathfinderMob* mob, bool alertSameType)
    : super(mob, false), alertSameType(alertSameType) {
    setRequiredControlFlags(Control::MoveControlFlag);
}

bool HurtByTargetGoal::canUse() {
    return canAttack(mob->getLastHurtByMob(), false);
}

void HurtByTargetGoal::start() {
    Mob* attacker = mob->getLastHurtByMob();
    mob->setTarget(attacker);
    if (alertSameType) alertOthers(attacker);
    super::start();
}

void HurtByTargetGoal::alertOthers(Mob* attacker) {
    EntityList others;
    mob->level->getEntitiesOfType(mob->getEntityTypeId(), mob->bb.grow(AlertRange, AlertRange, AlertRange), others);
    for (unsigned int i = 0; i < others.size(); i++) {
        Mob* other = (Mob*)others[i];
        if (other == mob || other->getTarget() != nullptr) continue;
        if (!canAttack(other, attacker, true, false)) continue;
        alertOther(other, attacker);
    }
}

void HurtByTargetGoal::alertOther(Mob* other, Mob* attacker) {
    other->setTarget(attacker);
}
