#ifndef NET_MINECRAFT_CLIENT_RENDERER_TILEENTITY__TileEntityRenderDispatcher_H__
#define NET_MINECRAFT_CLIENT_RENDERER_TILEENTITY__TileEntityRenderDispatcher_H__

//package net.minecraft.client.renderer.tileentity;

#include <map>
#include "../../../world/level/tile/entity/TileEntityRendererId.h"

class TileEntityRenderer;
class Level;
class Textures;
class TileEntity;
class Font;
class Mob;

class TileEntityRenderDispatcher
{
    using RendererMap = std::map<TileEntityRendererId, TileEntityRenderer*>;
    using RendererIterator = RendererMap::iterator;
    using RendererCIterator = RendererMap::const_iterator;

public:
    ~TileEntityRenderDispatcher();

    static TileEntityRenderDispatcher* getInstance();
    static void destroy();

    void setLevel(Level* level);
    void prepare(Level* level, Textures* textures, Font* font, Mob* player, float a);

    void render(TileEntity* e, float a);
    void render(TileEntity* entity, float x, float y, float z, float a);

    float distanceToSqr(float x, float y, float z);

    Font* getFont();

    TileEntityRenderer* getRenderer(TileEntity* entity);
    TileEntityRenderer* getRenderer(TileEntityRendererId rendererId);

    void onGraphicsReset();

private:
    TileEntityRenderDispatcher();

public:
    static float xOff, yOff, zOff;

    Textures* textures = nullptr;
    Level* level = nullptr;
    Mob* cameraEntity = nullptr;
    float playerRotY = 0;
    float playerRotX = 0;

    float xPlayer = 0, yPlayer = 0, zPlayer = 0;

private:
    static TileEntityRenderDispatcher* instance;

    Font* _font = nullptr;
    RendererMap _renderers;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_TILEENTITY__TileEntityRenderDispatcher_H__*/
