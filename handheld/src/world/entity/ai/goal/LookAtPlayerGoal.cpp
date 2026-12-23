#include "LookAtPlayerGoal.h"

#include "../control/LookControl.h"
#include "../../Mob.h"
#include "../../player/Player.h"
#include "../../../level/Level.h"

LookAtPlayerGoal::LookAtPlayerGoal(Mob* mob, float lookDistance, float probability)
    : mob(mob), lookDistance(lookDistance), probability(probability), lookAtId(0), lookTime(0) {
    setRequiredControlFlags(Control::LookControlFlag);
}

bool LookAtPlayerGoal::canUse() {
    if (mob->level->random.nextFloat() >= probability) return false;
    Player* player = mob->level->getNearestPlayer(mob, lookDistance);
    if (player == nullptr) return false;
    lookAtId = player->entityId;
    return true;
}

bool LookAtPlayerGoal::canContinueToUse() {
    Entity* lookAt = mob->level->getEntity(lookAtId);
    if (lookAt == nullptr || !lookAt->isAlive()) return false;
    if (mob->distanceToSqr(lookAt) > lookDistance * lookDistance) return false;
    return lookTime > 0;
}

void LookAtPlayerGoal::start() {
    lookTime = 40 + mob->level->random.nextInt(40);
}

void LookAtPlayerGoal::stop() {
    lookAtId = 0;
}

void LookAtPlayerGoal::tick() {
    Entity* lookAt = mob->level->getEntity(lookAtId);
    if (lookAt != nullptr) {
        mob->getLookControl()->setLookAt(
            lookAt->x, lookAt->y + lookAt->getHeadHeight(), lookAt->z, 10, (float)mob->getMaxHeadXRot()
        );
    }
    --lookTime;
}
