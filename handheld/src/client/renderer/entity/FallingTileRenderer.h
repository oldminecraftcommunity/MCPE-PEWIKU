#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__FallingTileRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__FallingTileRenderer_H__

//package net.minecraft.client.renderer.entity;

#include "EntityRenderer.h"

class TileRenderer;

class FallingTileRenderer : public EntityRenderer
{
    using super = EntityRenderer;

public:
    FallingTileRenderer();
    ~FallingTileRenderer() override;

    void render(Entity* e, float x, float y, float z, float rot, float a) override;

private:
    TileRenderer* tileRenderer;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_ENTITY__FallingTileRenderer_H__*/
