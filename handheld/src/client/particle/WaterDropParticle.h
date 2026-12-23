#ifndef NET_MINECRAFT_CLIENT_PARTICLE__WaterDropParticle_H__
#define NET_MINECRAFT_CLIENT_PARTICLE__WaterDropParticle_H__

#include "../../util/Mth.h"
#include "../../world/level/Level.h"
#include "../../world/level/material/Material.h"
#include "../../world/level/tile/LiquidTile.h"
#include "Particle.h"

class WaterDropParticle : public Particle
{
    using super = Particle;

public:
    WaterDropParticle(Level* level, float x, float y, float z, float xa, float ya, float za)
        : super(level, x, y, z, xa, ya, za) {
        xd *= 0.3f;
        yd = sharedRandom.nextFloat() * 0.2f + 0.1f;
        zd *= 0.3f;
        rCol = gCol = bCol = 1;
        tex = 16 + 3 + sharedRandom.nextInt(4);
        setSize(0.01f, 0.01f);
        gravity = 0.06f;
        lifetime = (int)(8 / (sharedRandom.nextFloat() * 0.8f + 0.2f));
    }

    void tick() override {
        xo = x;
        yo = y;
        zo = z;
        if (age++ >= lifetime) remove();

        yd -= gravity;
        move(xd, yd, zd);
        xd *= 0.98f;
        yd *= 0.98f;
        zd *= 0.98f;

        if (onGround) {
            if (sharedRandom.nextFloat() < 0.5f) remove();
            xd *= 0.7f;
            zd *= 0.7f;
        }

        const int xt = Mth::floor(x);
        const int yt = Mth::floor(y);
        const int zt = Mth::floor(z);
        const Material* m = level->getMaterial(xt, yt, zt);
        if ((m->isLiquid() || m->isSolid()) && y < yt + 1 - LiquidTile::getHeight(level->getData(xt, yt, zt))) {
            remove();
        }
    }
};

#endif /*NET_MINECRAFT_CLIENT_PARTICLE__WaterDropParticle_H__*/
