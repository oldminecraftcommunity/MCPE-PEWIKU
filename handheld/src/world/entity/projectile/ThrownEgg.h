#ifndef NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__ThrownEgg_H__
#define NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__ThrownEgg_H__

//package net.minecraft.world.entity->projectile;

#include "Throwable.h"
#include "../Mob.h"
#include "../animal/Chicken.h"
#include "../../level/Level.h"
#include "../../phys/HitResult.h"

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

    /*@Override*/
protected:
    void onHit(const HitResult& res) override {
        if (Entity* entity = res.getEntity(*level)) bump(entity);

        if (!level->isClientSide && sharedRandom.nextInt(8) == 0) {
            int count = 1;
            if (sharedRandom.nextInt(32) == 0) count = 4;
            for (int i = 0; i < count; i++) {
                Chicken* chicken = new Chicken(level);
                chicken->setAge(-20 * 60 * 20);
                chicken->moveTo(x, y, z, yRot, 0);
                level->addEntity(chicken);
            }
        }

        for (int i = 0; i < 6; i++)
            level->addParticle(PARTICLETYPE(snowballpoof), x, y, z, 0, 0, 0);

        if (!level->isClientSide) remove();
    }
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__ThrownEgg_H__*/
