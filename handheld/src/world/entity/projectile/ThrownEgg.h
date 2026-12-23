#ifndef NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__ThrownEgg_H__
#define NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__ThrownEgg_H__

//package net.minecraft.world.entity->projectile;

#include "Throwable.h"
#include "../Mob.h"

class ThrownEgg : public Throwable
{
    using super = Throwable;

public:
    ThrownEgg(Level* level) : super(level) { entityRendererId = ER_THROWNEGG_RENDERER; }

    ThrownEgg(Level* level, Mob* mob) : super(level, mob) { entityRendererId = ER_THROWNEGG_RENDERER; }

    ThrownEgg(Level* level, float x, float y, float z) : super(level, x, y, z) {
        entityRendererId = ER_THROWNEGG_RENDERER;
    }

    int getEntityTypeId() const override { return EntityTypes::IdThrownEgg; }

protected:
    void onHit(const HitResult& res) override;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__ThrownEgg_H__*/
