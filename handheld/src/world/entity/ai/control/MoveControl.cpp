#include "MoveControl.h"

#include <cmath>

#include "JumpControl.h"
#include "TurnEasing.h"
#include "../../Mob.h"
#include "../../../../util/Mth.h"

static const float MaxTurn = 30;

const float MoveControl::MIN_SPEED = 0.0005f;
const float MoveControl::MIN_SPEED_SQR = MIN_SPEED * MIN_SPEED;

MoveControl::MoveControl(Mob* mob)
:	mob(mob),
	wantedX(mob->x),
	wantedY(mob->y),
	wantedZ(mob->z),
	speedModifier(0),
	_hasWanted(false)
{
}

bool MoveControl::hasWanted() const
{
	return _hasWanted;
}

float MoveControl::getSpeedModifier() const
{
	return speedModifier;
}

void MoveControl::setWantedPosition(float x, float y, float z, float speedModifier)
{
	wantedX = x;
	wantedY = y;
	wantedZ = z;
	this->speedModifier = speedModifier;
	_hasWanted = true;
}

void MoveControl::tick()
{
	mob->setYya(0);
	if (!_hasWanted) return;
	_hasWanted = false;

	const int yFloor = Mth::floor(mob->bb.y0 + 0.01f);
	const float xd = wantedX - mob->x;
	const float zd = wantedZ - mob->z;
	const float yd = wantedY - yFloor;
	if (xd * xd + yd * yd + zd * zd < MIN_SPEED_SQR) return;

	const float yRotD = std::atan2(zd, xd) * Mth::RADDEG - 90;
	const TurnEasing& easing = mob->getTurnEasing();
	mob->yRot = Mth::turnTowards(mob->yRot, yRotD, easing.limit(MaxTurn));
	mob->setSpeed(speedModifier * mob->getMovementSpeed() * easing.getWalkShare(yRotD - mob->yRot));

	if (yd > 0 && xd * xd + zd * zd < 1) mob->getJumpControl()->jump();
}
