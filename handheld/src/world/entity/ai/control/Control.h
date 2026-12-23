#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__Control_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__Control_H__

//package net.minecraft.world.entity.ai.control;

// The parts of a mob a goal can take; goals that share one do not run together
class Control
{
public:
    static constexpr int MoveControlFlag = 1;
    static constexpr int LookControlFlag = 2;
    static constexpr int JumpControlFlag = 4;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__Control_H__*/
