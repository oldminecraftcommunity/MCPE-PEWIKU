#include "ArrowAttackGoal.h"

#include "../PathNavigation.h"
#include "../Sensing.h"
#include "../control/LookControl.h"
#include "../../monster/HumanoidMonster.h"
#include "../../../../util/Mth.h"

constexpr float AttackRadius = 10;
constexpr int SeeTimeBeforeStop = 20;

ArrowAttackGoal::ArrowAttackGoal(HumanoidMonster* mob, float speedModifier, int attackInterval)
    : mob(mob), speedModifier(speedModifier), attackInterval(attackInterval), attackTime(0), seeTime(0) {
    setRequiredControlFlags(Control::MoveControlFlag | Control::LookControlFlag);
}

bool ArrowAttackGoal::canUse() {
    return mob->getTarget() != nullptr;
}

bool ArrowAttackGoal::canContinueToUse() {
    return canUse() || !mob->getNavigation()->isDone();
}

void ArrowAttackGoal::stop() {
    seeTime = 0;
}

void ArrowAttackGoal::tick() {
    Mob* target = mob->getTarget();
    if (target == nullptr) return;

    const float distSqr = mob->distanceToSqr(target->x, target->bb.y0, target->z);
    const bool canSee = mob->getSensing()->canSee(target);
    seeTime = canSee ? seeTime + 1 : 0;

    if (distSqr > AttackRadius * AttackRadius || seeTime < SeeTimeBeforeStop)
        mob->getNavigation()->moveTo(target, speedModifier);
    else
        mob->getNavigation()->stop();

    mob->getLookControl()->setLookAt(target, 30, 30);

    attackTime = Mth::Max(attackTime - 1, 0);
    if (attackTime > 0 || !canSee || distSqr > AttackRadius * AttackRadius) return;
    mob->shootAt(target);
    attackTime = attackInterval;
}
