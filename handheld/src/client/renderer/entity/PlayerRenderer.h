#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__PlayerRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__PlayerRenderer_H__

#include "HumanoidMobRenderer.h"

class PlayerRenderer : public HumanoidMobRenderer
{
    using super = HumanoidMobRenderer;

public:
    PlayerRenderer(HumanoidModel* humanoidModel, float shadow);

    void setupPosition(Entity* mob, float x, float y, float z) override;
    void setupRotations(Entity* mob, float bob, float bodyRot, float a) override;

    void renderName(Mob* mob, float x, float y, float z) override;
};

#endif /* NET_MINECRAFT_CLIENT_RENDERER_ENTITY__PlayerRenderer_H__ */