#ifndef NET_MINECRAFT_WORLD_ENTITY_ITEM__PrimedTnt_H__
#define NET_MINECRAFT_WORLD_ENTITY_ITEM__PrimedTnt_H__

//package net.minecraft.world.entity.item;

#include "../Entity.h"
#include "../../level/Level.h"

class CompoundTag;

// Lit TNT. Its explosion counts as the deed of its owner
class PrimedTnt : public Entity
{
    using super = Entity;

public:
    PrimedTnt(Level* level);
    // The igniter becomes the owner, or passes its own one on, as an arrow or other TNT does
    PrimedTnt(Level* level, float x, float y, float z, Entity* igniter);

    void tick() override;

    bool isPickable() override;

    int getEntityTypeId() const override;
    int getOwnerId() const override { return ownerId; }

    float getShadowHeightOffs() override;

protected:
    void addAdditonalSaveData(CompoundTag& entityTag) override;
    void readAdditionalSaveData(const CompoundTag& tag) override;

private:
    void explode();

public:
    int life;

private:
    int ownerId;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_ITEM__PrimedTnt_H__*/
