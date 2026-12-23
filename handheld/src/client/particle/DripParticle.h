#ifndef NET_MINECRAFT_CLIENT_PARTICLE__DripParticle_H__
#define NET_MINECRAFT_CLIENT_PARTICLE__DripParticle_H__

#include "../../util/Mth.h"
#include "../../world/level/Level.h"
#include "../../world/level/material/Material.h"
#include "../../world/level/tile/LiquidTile.h"
#include "Particle.h"

// A drop of water or lava that hangs under a ceiling and falls
class DripParticle : public Particle
{
    using super = Particle;

public:
    DripParticle(Level* level, float x, float y, float z, const Material* material)
        : super(level, x, y, z, 0, 0, 0), material(material), hangTime(40) {
        xd = yd = zd = 0;
        if (material == Material::water) {
            rCol = 0.2f;
            gCol = 0.3f;
            bCol = 1;
        } else {
            rCol = 1;
            gCol = 0;
            bCol = 0;
        }
        tex = 7 * 16;
        size = 0.3f;
        gravity = 0.06f;
        lifetime = 60;
    }

    void tick() override {
        xo = x;
        yo = y;
        zo = z;
        if (age++ >= lifetime) remove();

        if (material == Material::lava) {
            rCol = 1;
            gCol = 16.0f / (56 - hangTime);
            bCol = 4.0f / (48 - hangTime);
        }
        yd -= gravity;
        if (hangTime-- > 0) {
            xd *= 0.02f;
            yd *= 0.02f;
            zd *= 0.02f;
        }
        move(xd, yd, zd);
        xd *= 0.98f;
        yd *= 0.98f;
        zd *= 0.98f;

        if (onGround) {
            if (material == Material::water) {
                remove();
                level->addParticle(PARTICLETYPE(splash), x, y, z, 0, 0, 0);
            }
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

    void render(Tesselator& t, float a, float xa, float ya, float za, float xa2, float za2) override {
        // A thin strip from the top middle of the drop sprite
        const float u0 = (tex % 16) / 16.0f;
        const float v0 = (tex / 16) / 16.0f;
        renderQuad(t, a, xa, ya, za, xa2, za2, u0 + 0.4375f / 16, u0 + 0.5625f / 16, v0, v0 + 0.25f / 16);
    }

    CellLight getLight() override {
        if (material == Material::lava) return CellLight(Level::MAX_BRIGHTNESS, 0);
        return super::getLight();
    }

private:
    const Material* material;
    int hangTime;
};

#endif /*NET_MINECRAFT_CLIENT_PARTICLE__DripParticle_H__*/
