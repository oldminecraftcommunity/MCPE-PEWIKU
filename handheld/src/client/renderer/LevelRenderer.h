#ifndef NET_MINECRAFT_CLIENT_RENDERER__LevelRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER__LevelRenderer_H__

//package net.minecraft.client.renderer;

#include "../../world/level/LevelListener.h"
#include "../../world/phys/Vec3.h"
#include "RebuildQueue.h"
#include "RenderChunk.h"
#include "RenderList.h"
#include "TileCracks.h"
#include "entity/EntityShadows.h"
#include "gles.h"
#include <vector>

class Minecraft;
class Textures;
class Culler;
class Chunk;
class TileRenderer;
class Level;
class Mob;
class Particle;
class Player;
class HitResult;
class AABB;
class TripodCamera;

class LevelRenderer : public LevelListener
{
public:
    static constexpr int CHUNK_SIZE = 16;

    float xOld = -9999;
    float yOld = -9999;
    float zOld = -9999;
    float destroyProgress = 0;

    LevelRenderer(Minecraft* mc);
    ~LevelRenderer() override;

    void setLevel(Level* level);
    void allChanged() override;

    int render(Mob* player, int layer, float alpha);
    void renderDebug(const AABB& b, float a) const;

    void renderSky(float alpha);
    // Clouds are a plane over the camera reaching radius blocks from it to every side. It is made of squares,
    // because GL fog can be counted only at their corners.
    void renderClouds(float alpha, float radius, float squareSize);
    void renderEntities(Vec3 cam, Culler* culler, float a);
    void renderSameAsLast(int layer, float alpha);
    void renderHit(Player* player, const HitResult& h, int mode, /*ItemInstance*/ void* inventoryItem, float a);
    void renderHitOutline(Player* player, const HitResult& h, int mode, /*ItemInstance*/ void* inventoryItem, float a);
    void
    renderHitOutlineBold(Player* player, const HitResult& h, int mode, /*ItemInstance*/ void* inventoryItem, float a);
    void renderHitSelect(Player* player, const HitResult& h, int mode, /*ItemInstance*/ void* inventoryItem, float a);
    // In the tiles that mobs are breaking
    void renderMobCracks(Mob* camera, float a);
    void entityAdded(Entity* entity) override;
    void entityRemoved(Entity* entity) override;

    void tick();
    // As many as there is time for in a frame
    void updateDirtyChunks(const Mob& camera);
    // For a picture, however long it takes
    void updateVisibleChunks();
    void setDirty(int x0, int y0, int z0, int x1, int y1, int z1);
    void tileChanged(int x, int y, int z) override;
    void setTilesDirty(int x0, int y0, int z0, int x1, int y1, int z1) override;
    void cull(Culler* culler, float a);

    //void addParticle(ParticleType::Id name, float x, float y, float z, float xa, float ya, float za, int data);
    void
    addParticle(const std::string& name, float x, float y, float z, float xa, float ya, float za, int data) override;
    // Adds the particle if it is near the camera; NULL when it is not
    Particle*
    createParticle(const std::string& name, float x, float y, float z, float xa, float ya, float za, int data);
    void playSound(const std::string& name, float x, float y, float z, float volume, float pitch) override;
    void takePicture(TripodCamera* cam, Entity* entity) override;

    void levelEvent(Player* source, int type, int x, int y, int z, int data) override;

    std::string gatherStats1();

    void render(const AABB& b) const;
    void onGraphicsReset();

private:
    void generateSky();
    void destroyTileEffect(int x, int y, int z, int data);
    void renderShadows(Entity* const* entities, int count, float a);
    // stage: from 0 to 9
    void renderCracks(const Mob* camera, const TilePos& pos, int stage, float a);

    int renderChunks(int from, int to, int layer, float alpha);
    void resortChunks(int xc, int yc, int zc);
    void deleteChunks();
    __inline int getLinearCoord(int x, int y, int z) { return (z * yChunks + y) * xChunks + x; }
    int noEntityRenderFrames = 2;
    int totalEntities = 0;
    int renderedEntities = 0;
    int culledEntities = 0;

    int cullStep = 0;
    //static const int renderListsLength = 4;
    RenderList renderList; //[renderListsLength];

    int totalChunks = 0, offscreenChunks = 0, renderedChunks = 0, emptyChunks = 0;

    int xMinChunk = 0, yMinChunk = 0, zMinChunk = 0;
    int xMaxChunk = 0, yMaxChunk = 0, zMaxChunk = 0;

    Level* level = nullptr;
    RebuildQueue<Chunk> dirtyChunks;

    Chunk** chunks = nullptr;
    Chunk** sortedChunks = nullptr;
    int chunksLength;

public:
    TileRenderer* tileRenderer = nullptr;

private:
    int xChunks = 0, yChunks = 0, zChunks = 0;
    Minecraft* mc;

    int lastViewDistance = -1;

    int ticks = 0;
    // Moves the clouds; stands still while textures don't animate
    int cloudTicks = 0;

    int numBuffers;
    GLuint* chunkBuffers;
    RenderChunk sky;
    EntityShadows shadows;
    TileCracks mobCracks;

    //    /*public*/ std::vector<TileEntity*> renderableTileEntities;
    Textures* textures;
    //    /*private*/ TileRenderer tileRenderer;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__LevelRenderer_H__*/
