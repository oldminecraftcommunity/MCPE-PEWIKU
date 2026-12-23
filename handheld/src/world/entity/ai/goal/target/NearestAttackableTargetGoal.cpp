#include "NearestAttackableTargetGoal.h"

#include "../../../PathfinderMob.h"
#include "../../../player/Player.h"
#include "../../../../level/Level.h"

NearestAttackableTargetGoal::NearestAttackableTargetGoal(
    PathfinderMob* mob, int randomInterval, bool mustSee, bool mustReach
)
    : super(mob, mustSee, mustReach), randomInterval(randomInterval), targetId(0) {
    setRequiredControlFlags(Control::MoveControlFlag);
}

bool NearestAttackableTargetGoal::canUse() {
    if (randomInterval > 0 && mob->random.nextInt(randomInterval) != 0) return false;

    Player* player = mob->level->getNearestAttackablePlayer(mob, mob->getFollowRange());
    if (!canAttack(player, false)) return false;
    targetId = player->entityId;
    return true;
}

void NearestAttackableTargetGoal::start() {
    mob->setTarget(mob->level->getMob(targetId));
    super::start();
}
