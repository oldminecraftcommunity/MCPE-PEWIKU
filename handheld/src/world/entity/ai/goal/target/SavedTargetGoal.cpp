#include "SavedTargetGoal.h"

#include "../../../PathfinderMob.h"
#include "../../../../level/Level.h"

SavedTargetGoal::SavedTargetGoal(PathfinderMob* mob, SavedTarget& saved)
:	super(mob, true),
	saved(saved),
	targetId(0)
{
	setRequiredControlFlags(Control::MoveControlFlag);
}

bool SavedTargetGoal::canUse()
{
	if (saved.isEmpty()) return false;
	Mob* target = saved.find(mob);
	if (target == NULL && saved.isPlayer()) return false;

	saved = SavedTarget();
	// It need not be seen right away
	if (!canAttack(mob, target, false, false)) return false;
	targetId = target->entityId;
	return true;
}

void SavedTargetGoal::start()
{
	mob->setTarget(mob->level->getMob(targetId));
	super::start();
}
