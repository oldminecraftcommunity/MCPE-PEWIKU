#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__JumpControl_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__JumpControl_H__

//package net.minecraft.world.entity.ai.control;

#include "Control.h"

class Mob;

// Makes the mob jump on its next AI tick
class JumpControl : public Control
{
public:
    JumpControl(Mob* mob);

    void jump();
    void tick();

private:
    Mob* mob;
    bool _jump;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__JumpControl_H__*/
