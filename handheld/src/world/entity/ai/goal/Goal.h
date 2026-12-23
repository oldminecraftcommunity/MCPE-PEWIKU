#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__Goal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__Goal_H__

//package net.minecraft.world.entity.ai.goal;

#include "../control/Control.h"

// One behaviour of a mob, run by a GoalSelector
class Goal
{
public:
    Goal() : requiredControlFlags(0) {}
    virtual ~Goal() = default;

    virtual bool canUse() = 0;
    virtual bool canContinueToUse() { return canUse(); }
    virtual bool canInterrupt() { return true; }

    virtual void start() {}
    virtual void stop() {}
    virtual void tick() {}

    void setRequiredControlFlags(int flags) { requiredControlFlags = flags; }
    int getRequiredControlFlags() const { return requiredControlFlags; }

private:
    int requiredControlFlags;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__Goal_H__*/
