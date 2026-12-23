#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__EntityRenderDispatcher_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__EntityRenderDispatcher_H__

//package net.minecraft.client.renderer.entity;

#include <map>
#include "../LightTexture.h"
#include "../../../world/entity/EntityRendererId.h"

class EntityRenderer;
class Level;
class Font;
class Textures;
class ItemInHandRenderer;
class Minecraft;
class Textures;
class Options;
class Entity;
class Mob;

class EntityRenderDispatcher
{
    using RendererMap = std::map<EntityRendererId, EntityRenderer*>;
    using RendererIterator = RendererMap::iterator;
    using RendererCIterator = RendererMap::const_iterator;

public:
    EntityRenderDispatcher();
    ~EntityRenderDispatcher();
    static EntityRenderDispatcher* getInstance();

    static void destroy();

    void prepare(Level* level, Font* font, Mob* player, Options* options, float a);

    void render(Entity* entity, float a);
    // In a light other than that of the place where the entity is
    void render(Entity* entity, float x, float y, float z, float rot, float a, const LightTexture::Color& light);
    // That of the entity being drawn
    const LightTexture::Color& getLight() const { return light; }
    EntityRenderer* getRenderer(Entity* entity);
    EntityRenderer* getRenderer(EntityRendererId rendererId);

    void setLevel(Level* level);
    void setMinecraft(Minecraft* minecraft);

    float distanceToSqr(float x, float y, float z);

    Font* getFont();

    void onGraphicsReset();

private:
    void assign(EntityRendererId id, EntityRenderer* renderer);

public:
    ItemInHandRenderer* itemInHandRenderer;

    //TripodCameraRenderer tripodCameraRenderer;

    static float xOff, yOff, zOff;

    Textures* textures = nullptr;
    Level* level = nullptr;
    Minecraft* minecraft = nullptr;
    Mob* cameraEntity = nullptr;

    float playerRotY = 0;
    float playerRotX = 0;
    Options* options = nullptr;

    float xPlayer = 0, yPlayer = 0, zPlayer = 0;

private:
    static EntityRenderDispatcher* instance;

    LightTexture::Color light = {1, 1, 1};
    Font* _font = nullptr;
    // For onGraphicsReset etc
    RendererMap _renderers;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_ENTITY__EntityRenderDispatcher_H__*/
