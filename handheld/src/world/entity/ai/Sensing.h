#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_SENSING__Sensing_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_SENSING__Sensing_H__

//package net.minecraft.world.entity.ai.sensing;

#include <set>

class Entity;
class Mob;

// Remembers for one tick which entities the mob can see, so goals share one ray test
class Sensing
{
public:
    Sensing(Mob* mob);

    void tick();
    bool canSee(Entity* target);

private:
    Mob* mob;
    std::set<Entity*> seen;
    std::set<Entity*> unseen;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_SENSING__Sensing_H__*/
