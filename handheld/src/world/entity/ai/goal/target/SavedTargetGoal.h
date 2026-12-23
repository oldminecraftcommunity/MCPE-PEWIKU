#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL_TARGET__SavedTargetGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL_TARGET__SavedTargetGoal_H__

#include "TargetGoal.h"
#include "../../SavedTarget.h"

// Goes on with the target that the mob had when the world was saved
class SavedTargetGoal : public TargetGoal
{
    using super = TargetGoal;

public:
    SavedTargetGoal(PathfinderMob* mob, SavedTarget& saved);

    bool canUse() override;
    bool canContinueToUse() override;
    void start() override;

private:
    SavedTarget& saved;
    int targetId;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL_TARGET__SavedTargetGoal_H__*/
