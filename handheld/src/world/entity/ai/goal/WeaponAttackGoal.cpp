#include "WeaponAttackGoal.h"

#include "../../monster/HumanoidMonster.h"

constexpr int ArrowInterval = 60;

WeaponAttackGoal::WeaponAttackGoal(HumanoidMonster* mob, float speedModifier, bool trackTarget)
    : mob(mob),
      meleeGoal(mob, speedModifier, trackTarget),
      arrowGoal(mob, speedModifier, ArrowInterval),
      current(&meleeGoal) {
    setRequiredControlFlags(Control::MoveControlFlag | Control::LookControlFlag);
}

Goal* WeaponAttackGoal::getGoalForWeapon() {
    if (mob->fightsWithBow()) return &arrowGoal;
    return &meleeGoal;
}

bool WeaponAttackGoal::canUse() {
    current = getGoalForWeapon();
    return current->canUse();
}

bool WeaponAttackGoal::canContinueToUse() {
    return current == getGoalForWeapon() && current->canContinueToUse();
}

void WeaponAttackGoal::start() {
    current->start();
}

void WeaponAttackGoal::stop() {
    current->stop();
}

void WeaponAttackGoal::tick() {
    current->tick();
}
