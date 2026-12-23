#ifndef NET_MINECRAFT_WORLD_ENTITY__HangingEntity_H__
#define NET_MINECRAFT_WORLD_ENTITY__HangingEntity_H__

#include "Entity.h"
class HangingEntity : public Entity
{
    using super = Entity;

public:
    HangingEntity(Level* level);
    HangingEntity(Level* level, int xTile, int yTile, int zTile, int dir);
    void init();
    void setDir(int dir);
    void setPosition(int x, int y, int z);
    void tick() override;
    virtual bool survives();
    bool isPickable() override;
    bool interact(Player* player) override;
    void move(float xa, float ya, float za) override;
    void push(float xa, float ya, float za) override;
    void addAdditonalSaveData(CompoundTag& tag) override;
    void readAdditionalSaveData(const CompoundTag& tag) override;
    virtual int getWidth() = 0;
    virtual int getHeight() = 0;
    virtual void dropItem() = 0;
    bool isHangingEntity() override;
    bool findLightCell(int& x, int& y, int& z) override;
    CellLight getLight() override;
    bool hurt(const DamageSource& source, int damage) override;

private:
    float offs(int w);

public:
    int dir = 0;
    int xTile = 0, yTile = 0, zTile = 0;

private:
    int checkInterval = 0;
};

#endif /* NET_MINECRAFT_WORLD_ENTITY__HangingEntity_H__ */