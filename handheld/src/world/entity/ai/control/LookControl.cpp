#include "LookControl.h"

#include <cmath>

#include "BodyControl.h"
#include "TurnEasing.h"
#include "../PathNavigation.h"
#include "../../Mob.h"
#include "../../../../util/Mth.h"

constexpr float IdleHeadTurn = 10;

LookControl::LookControl(Mob* mob) : mob(mob), yMax(0), xMax(0), hasWanted(false), wantedX(0), wantedY(0), wantedZ(0) {}

void LookControl::setLookAt(Entity* target, float yMax, float xMax) {
    const float y = target->isMob() ? target->y + target->getHeadHeight() : (target->bb.y0 + target->bb.y1) / 2;
    setLookAt(target->x, y, target->z, yMax, xMax);
}

void LookControl::setLookAt(float x, float y, float z, float yMax, float xMax) {
    wantedX = x;
    wantedY = y;
    wantedZ = z;
    this->yMax = yMax;
    this->xMax = xMax;
    hasWanted = true;
}

void LookControl::tick() {
    mob->xRot = 0;
    if (hasWanted) {
        hasWanted = false;
        const float xd = wantedX - mob->x;
        const float yd = wantedY - (mob->y + mob->getHeadHeight());
        const float zd = wantedZ - mob->z;
        const float sd = std::sqrt(xd * xd + zd * zd);
        const float yRotD = std::atan2(zd, xd) * Mth::RADDEG - 90;
        const float xRotD = -std::atan2(yd, sd) * Mth::RADDEG;
        mob->xRot = Mth::turnTowards(mob->xRot, xRotD, xMax);
        mob->yHeadRot = Mth::turnTowards(mob->yHeadRot, yRotD, mob->getTurnEasing().limit(yMax));
    } else {
        mob->yHeadRot = Mth::turnTowards(mob->yHeadRot, mob->yBodyRot, IdleHeadTurn);
    }

    // A walking mob looks no further aside than its neck lets it
    if (!mob->getNavigation()->isDone()) {
        const float headDiff = Mth::wrapDegrees(mob->yHeadRot - mob->yBodyRot);
        if (headDiff < -BodyControl::MAX_HEAD_TURN) mob->yHeadRot = mob->yBodyRot - BodyControl::MAX_HEAD_TURN;
        if (headDiff > BodyControl::MAX_HEAD_TURN) mob->yHeadRot = mob->yBodyRot + BodyControl::MAX_HEAD_TURN;
    }
}
