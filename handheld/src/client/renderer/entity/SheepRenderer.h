#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__SheepRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__SheepRenderer_H__

//package net.minecraft.client.renderer.entity;

#include "MobRenderer.h"
class Mob;

class SheepRenderer : public MobRenderer
{
    using super = MobRenderer;

public:
    SheepRenderer(Model* model, Model* armor, float shadow);
    ~SheepRenderer() override;

protected:
    int prepareArmor(Mob* sheep, int layer, float a) override;
    void renderModel(Mob* sheep, float time, float r, float bob, float yRot, float xRot, float scale) override;

private:
    void setWoolColor(int color);
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_ENTITY__SheepRenderer_H__*/
