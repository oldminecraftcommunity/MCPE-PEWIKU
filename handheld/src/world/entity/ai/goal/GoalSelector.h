#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__GoalSelector_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__GoalSelector_H__

//package net.minecraft.world.entity.ai.goal;

#include <memory>
#include <vector>

#include "Goal.h"

// Runs the goals of a mob: a lower priority number goes first, and goals
// that share a control run together only if the busy one lets itself be interrupted
class GoalSelector
{
public:
    // Takes the goal over
    void addGoal(int prio, Goal* goal);

    void tick();

private:
    struct InternalGoal {
        InternalGoal(int prio, Goal* goal);

        std::unique_ptr<Goal> goal;
        int prio;
        bool isUsing;
        bool toStart;
    };

    bool canUseInSystem(const InternalGoal& goal) const;
    static bool canCoExist(const InternalGoal& a, const InternalGoal& b);

    std::vector<InternalGoal> goals;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__GoalSelector_H__*/
