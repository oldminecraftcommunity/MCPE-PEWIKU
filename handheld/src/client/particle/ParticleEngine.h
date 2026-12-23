#ifndef NET_MINECRAFT_CLIENT_PARTICLE__ParticleEngine_H__
#define NET_MINECRAFT_CLIENT_PARTICLE__ParticleEngine_H__

//package net.minecraft.client.particle;

#include <vector>
#include "../../world/entity/Entity.h"
#include "../../world/level/tile/Tile.h"
#include "../renderer/gles.h"

class Textures;
class Level;
class Particle;
using ParticleList = std::vector<Particle*>;

class ParticleEngine
{
public:
    static constexpr int MISC_TEXTURE = 0;
    static constexpr int TERRAIN_TEXTURE = 1;
    static constexpr int ITEM_TEXTURE = 2;
    static constexpr int ENTITY_PARTICLE_TEXTURE = 3;
    static constexpr int FLAME_TEXTURE = 4;

    static constexpr int TEXTURE_COUNT = 5;

    ParticleEngine(Level* level, Textures* textures);
    ~ParticleEngine();

    void add(Particle* p);
    void destroy(int x, int y, int z);
    // For a tile that is already gone
    void destroy(int x, int y, int z, Tile* tile, int data);

    void tick();
    void render(Entity* player, float a);
    void renderLit(Entity* player, float a);

    void setLevel(Level* level);

    void crack(int x, int y, int z, int face);

    std::string countParticles();

protected:
    void clear();

    Level* level;

private:
    ParticleList particles[TEXTURE_COUNT];
    Textures* textures;
    Random random;
};

#endif /*NET_MINECRAFT_CLIENT_PARTICLE__ParticleEngine_H__*/
