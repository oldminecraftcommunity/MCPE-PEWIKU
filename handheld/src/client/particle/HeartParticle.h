#ifndef NET_MINECRAFT_CLIENT_PARTICLE__HeartParticle_H__
#define NET_MINECRAFT_CLIENT_PARTICLE__HeartParticle_H__

//package net.minecraft.client.particle;

#include "Particle.h"

// A heart that floats up from an animal in love
class HeartParticle : public Particle
{
    using super = Particle;

public:
    HeartParticle(Level* level, float x, float y, float z, float xa, float ya, float za);

    void tick() override;
    void render(Tesselator& t, float a, float xa, float ya, float za, float xa2, float za2) override;

private:
    float oSize;
};

#endif /*NET_MINECRAFT_CLIENT_PARTICLE__HeartParticle_H__*/
