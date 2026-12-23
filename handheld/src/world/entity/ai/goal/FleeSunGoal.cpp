#include "FleeSunGoal.h"

#include "../PathNavigation.h"
#include "../../PathfinderMob.h"
#include "../../../level/Level.h"
#include "../../../../util/Mth.h"

constexpr int Tries = 10;

FleeSunGoal::FleeSunGoal(PathfinderMob* mob, float speedModifier) : mob(mob), speedModifier(speedModifier) {
    setRequiredControlFlags(Control::MoveControlFlag);
}

bool FleeSunGoal::canUse() {
    Level* level = mob->level;
    if (!level->isDay() || !mob->isOnFire()) return false;
    if (!level->canSeeSky(Mth::floor(mob->x), (int)mob->bb.y0, Mth::floor(mob->z))) return false;
    return findHidePos(wanted);
}

bool FleeSunGoal::canContinueToUse() {
    return !mob->getNavigation()->isDone();
}

void FleeSunGoal::start() {
    mob->getNavigation()->moveTo(wanted.x, wanted.y, wanted.z, speedModifier);
}

// A spot out of the sky that the mob likes, within 10 tiles across and 3 up or down
bool FleeSunGoal::findHidePos(Vec3& outPos) {
    Level* level = mob->level;
    Random& random = level->random;
    for (int i = 0; i < Tries; i++) {
        const int x = Mth::floor(mob->x + random.nextInt(20) - 10);
        const int y = Mth::floor(mob->bb.y0 + random.nextInt(6) - 3);
        const int z = Mth::floor(mob->z + random.nextInt(20) - 10);
        if (!level->canSeeSky(x, y, z) && mob->getWalkTargetValue(x, y, z) < 0) {
            outPos.set((float)x, (float)y, (float)z);
            return true;
        }
    }
    return false;
}
