#ifndef NET_MINECRAFT_WORLD_ENTITY__EntityEvent_H__
#define NET_MINECRAFT_WORLD_ENTITY__EntityEvent_H__

//package net.minecraft.world.entity;

class EntityEvent
{
public:
    static constexpr char JUMP = 1;
    static constexpr char HURT = 2;
    static constexpr char DEATH = 3;
    static constexpr char START_ATTACKING = 4;
    static constexpr char STOP_ATTACKING = 5;

    static constexpr char TAMING_FAILED = 6;
    static constexpr char TAMING_SUCCEEDED = 7;
    static constexpr char SHAKE_WETNESS = 8;

    static constexpr char USE_ITEM_COMPLETE = 9;

    static constexpr char EAT_GRASS = 10;

    static constexpr char IN_LOVE_HEARTS = 18;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY__EntityEvent_H__*/
