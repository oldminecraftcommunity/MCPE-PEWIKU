#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__LookControl_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__LookControl_H__

//package net.minecraft.world.entity.ai.control;

#include "Control.h"

class Entity;
class Mob;

// Turns the head of the mob, apart from its body, to where a goal wants it to look
class LookControl : public Control
{
public:
    LookControl(Mob* mob);

    // At the eyes of a mob, or the middle of another entity
    void setLookAt(Entity* target, float yMax, float xMax);
    void setLookAt(float x, float y, float z, float yMax, float xMax);

    void tick();

private:
    Mob* mob;
    float yMax, xMax;
    bool hasWanted;
    float wantedX, wantedY, wantedZ;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__LookControl_H__*/
