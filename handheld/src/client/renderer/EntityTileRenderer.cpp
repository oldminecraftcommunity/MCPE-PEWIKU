#include "EntityTileRenderer.h"
#include "gles.h"
#include "tileentity/ChestRenderer.h"

EntityTileRenderer* EntityTileRenderer::instance = new EntityTileRenderer();

void EntityTileRenderer::render() {
    TileEntityRenderDispatcher::getInstance()->render(&chest, -0.5f, -0.5f, -0.5f, 0);
}

void EntityTileRenderer::addIcon(float light, float alpha) {
    static_cast<ChestRenderer*>(TileEntityRenderDispatcher::getInstance()->getRenderer(&chest))->addIcon(light, alpha);
}
