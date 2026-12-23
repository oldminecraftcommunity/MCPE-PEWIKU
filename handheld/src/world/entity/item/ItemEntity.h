#ifndef NET_MINECRAFT_WORLD_ENTITY_ITEM__ItemEntity_H__
#define NET_MINECRAFT_WORLD_ENTITY_ITEM__ItemEntity_H__

//package net.minecraft.world.entity.item;

#include "../../item/ItemInstance.h"
#include "../../entity/Entity.h"
#include "../../../SharedConstants.h"

class Level;
class ItemInstance;

class ItemEntity : public Entity
{
    using super = Entity;

    static constexpr int LIFETIME = 5 * 60 * SharedConstants::TicksPerSecond;

public:
    ItemEntity(Level* level);
    ItemEntity(Level* level, float x, float y, float z, const ItemInstance& item);
    ~ItemEntity() override;

    void tick() override;
    bool hurt(const DamageSource& source, int damage) override;
    void playerTouch(Player* player) override;
    bool isItemEntity() override;
    int getEntityTypeId() const override;
    int getLifeTime() const;

protected:
    AABB getWaterBox() override;
    void burn(int dmg) override;

    void addAdditonalSaveData(CompoundTag& entityTag) override;
    void readAdditionalSaveData(const CompoundTag& tag) override;

private:
    bool checkInTile(float x, float y, float z);

public:
    ItemInstance item;
    int age;
    int throwTime;
    float bobOffs;

private:
    int tickCount;
    int health;
    int lifeTime;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_ITEM__ItemEntity_H__*/
