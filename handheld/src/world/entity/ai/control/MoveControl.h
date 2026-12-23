#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__MoveControl_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__MoveControl_H__

//package net.minecraft.world.entity.ai.control;

#include "Control.h"

class Mob;

// Walks the mob towards one point a tick, set by its PathNavigation
class MoveControl : public Control
{
public:
    static constexpr float MIN_SPEED = 0.0005f;
    static constexpr float MIN_SPEED_SQR = MIN_SPEED * MIN_SPEED;

    MoveControl(Mob* mob);
    virtual ~MoveControl() = default;

    bool hasWanted() const;
    // The speed is a factor of the mob's movement speed
    float getSpeedModifier() const;
    void setWantedPosition(float x, float y, float z, float speedModifier);

    virtual void tick();

protected:
    Mob* mob;
    float wantedX, wantedY, wantedZ;
    float speedModifier;
    bool _hasWanted;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__MoveControl_H__*/
