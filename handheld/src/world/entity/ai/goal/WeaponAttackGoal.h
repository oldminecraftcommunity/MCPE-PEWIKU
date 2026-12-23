#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__WeaponAttackGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__WeaponAttackGoal_H__

#include "ArrowAttackGoal.h"
#include "MeleeAttackGoal.h"

class HumanoidMonster;

// Shoots while the monster fights with a bow, and fights hand to hand otherwise
class WeaponAttackGoal : public Goal
{
public:
    WeaponAttackGoal(HumanoidMonster* mob, float speedModifier, bool trackTarget);

    bool canUse() override;
    bool canContinueToUse() override;
    void start() override;
    void stop() override;
    void tick() override;

private:
    Goal* getGoalForWeapon();

    HumanoidMonster* mob;
    MeleeAttackGoal meleeGoal;
    ArrowAttackGoal arrowGoal;
    Goal* current;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__WeaponAttackGoal_H__*/
