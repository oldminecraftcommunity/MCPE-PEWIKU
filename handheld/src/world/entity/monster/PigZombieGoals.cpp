#include "PigZombieGoals.h"

#include "PigZombie.h"

PigZombieHurtByOtherGoal::PigZombieHurtByOtherGoal(PigZombie* pigZombie) : super(pigZombie, true) {}

bool PigZombieHurtByOtherGoal::canUse() {
    Mob* attacker = mob->getLastHurtByMob();
    return attacker != nullptr && attacker->isPlayer() && super::canUse();
}

void PigZombieHurtByOtherGoal::alertOther(Mob* other, Mob* attacker) {
    super::alertOther(other, attacker);
    ((PigZombie*)other)->alert(attacker);
}
