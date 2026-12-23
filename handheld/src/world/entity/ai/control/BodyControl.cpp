#include "BodyControl.h"

#include "MoveControl.h"
#include "../../Mob.h"
#include "../../../../util/Mth.h"

constexpr float MaxBodyTurn = 25;
constexpr float HeadMovedTurn = 15;
constexpr int TicksBeforeTurn = 10;

BodyControl::BodyControl(Mob* mob) : mob(mob), timeStill(0), lastHeadY(0) {}

void BodyControl::clientTick() {
    const float xd = mob->x - mob->xo;
    const float zd = mob->z - mob->zo;
    if (xd * xd + zd * zd > MoveControl::MIN_SPEED_SQR) {
        mob->yBodyRot = Mth::turnTowards(mob->yBodyRot, mob->yRot, MaxBodyTurn);
        mob->yHeadRot = Mth::turnTowards(mob->yBodyRot, mob->yHeadRot, MAX_HEAD_TURN);
        lastHeadY = mob->yHeadRot;
        timeStill = 0;
        return;
    }

    // Standing, the body follows a head that stays turned, slower after a while
    float maxTurn = MAX_HEAD_TURN;
    if (Mth::abs(mob->yHeadRot - lastHeadY) > HeadMovedTurn) {
        timeStill = 0;
        lastHeadY = mob->yHeadRot;
    } else if (++timeStill > TicksBeforeTurn) {
        maxTurn = Mth::Max(1 - (timeStill - TicksBeforeTurn) / 10.0f, 0.0f) * MAX_HEAD_TURN;
    }
    mob->yBodyRot = Mth::turnTowards(mob->yHeadRot, mob->yBodyRot, maxTurn);
    mob->yRot = mob->yBodyRot;
}
