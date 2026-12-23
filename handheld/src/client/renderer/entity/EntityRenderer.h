#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__EntityRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__EntityRenderer_H__

//package net.minecraft.client.renderer.entity;

#include <string>
#include "../../model/HumanoidModel.h"

class Textures;
class Tesselator;
class EntityRenderDispatcher;
class Entity;
class AABB;
class Font;

class EntityRenderer
{
protected:
    EntityRenderer();

public:
    virtual ~EntityRenderer() = default;
    void init(EntityRenderDispatcher* entityRenderDispatcher);

    virtual void render(Entity* entity, float x, float y, float z, float rot, float a) = 0;
    static void render(const AABB& bb, float xo, float yo, float zo);
    static void renderFlat(const AABB& bb);

    Font* getFont();

    // Flames and smoke over a burning entity, at the rate of 0.12 at 60 frames whatever the frame rate
    void postRender(Entity* entity);

    // Zero when there is no shadow under the entity
    virtual float getShadowRadius(Entity* entity);

    virtual void onGraphicsReset() {}

protected:
    void bindTexture(const std::string& resourceName);

    // The radius of the shadow in widths of the entity
    float shadowScale;
    static EntityRenderDispatcher* entityRenderDispatcher;

private:
    void emitFlame(Entity* entity);
    void emitSmoke(Entity* entity);
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_ENTITY__EntityRenderer_H__*/
