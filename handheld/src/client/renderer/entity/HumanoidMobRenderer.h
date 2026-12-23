#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__HumanoidMobRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__HumanoidMobRenderer_H__

//package net.minecraft.client.renderer.entity;

#include "MobRenderer.h"

class HumanoidModel;
class Mob;

class HumanoidMobRenderer : public MobRenderer
{
    using super = MobRenderer;

public:
    HumanoidMobRenderer(HumanoidModel* humanoidModel, float shadow);
    ~HumanoidMobRenderer() override;

    void renderHand();
    void render(Entity* mob_, float x, float y, float z, float rot, float a) override;
    void onGraphicsReset() override;
    float getShadowRadius(Entity* mob) override;

protected:
    void additionalRendering(Mob* mob, float a) override;
    int prepareArmor(Mob* mob, int layer, float a) override;

private:
    HumanoidModel* humanoidModel;
    // The legs layer sits closer to the body than the others
    HumanoidModel* armorModel;
    HumanoidModel* legsArmorModel;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_ENTITY__HumanoidMobRenderer_H__*/
