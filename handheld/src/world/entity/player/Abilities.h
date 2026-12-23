#ifndef NET_MINECRAFT_WORLD_ENTITY_PLAYER__Abilities_H__
#define NET_MINECRAFT_WORLD_ENTITY_PLAYER__Abilities_H__

//package net.minecraft.world.entity.player;

class Abilities
{
public:
    Abilities() : invulnerable(false), flying(false), mayfly(false), instabuild(false) {}

    bool invulnerable;
    bool flying;
    bool mayfly;
    bool instabuild;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_PLAYER__Abilities_H__*/
