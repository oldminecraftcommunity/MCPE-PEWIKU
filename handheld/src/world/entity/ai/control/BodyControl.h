#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__BodyControl_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__BodyControl_H__

//package net.minecraft.world.entity.ai.control;

class Mob;

// Turns the body after the walk, or after the head when the mob stands still
class BodyControl
{
public:
    // How far the head turns from the body
    static constexpr float MAX_HEAD_TURN = 75;

    BodyControl(Mob* mob);

    void clientTick();

private:
    Mob* mob;
    int timeStill;
    float lastHeadY;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__BodyControl_H__*/
