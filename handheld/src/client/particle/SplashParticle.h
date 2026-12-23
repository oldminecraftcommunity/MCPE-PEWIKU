#ifndef NET_MINECRAFT_CLIENT_PARTICLE__SplashParticle_H__
#define NET_MINECRAFT_CLIENT_PARTICLE__SplashParticle_H__

//package net.minecraft.client.particle;

#include "WaterDropParticle.h"

class SplashParticle : public WaterDropParticle
{
    using super = WaterDropParticle;

public:
    SplashParticle(Level* level, float x, float y, float z, float xa, float ya, float za)
        : super(level, x, y, z, xa, ya, za) {
        gravity = 0.04f;
        tex = 16 + 4 + sharedRandom.nextInt(4);
        if (ya == 0 && (xa != 0 || za != 0)) {
            xd = xa;
            yd = 0.1f;
            zd = za;
        }
    }
};

#endif /*NET_MINECRAFT_CLIENT_PARTICLE__SplashParticle_H__*/
