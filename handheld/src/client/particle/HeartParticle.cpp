#include "HeartParticle.h"

constexpr int HeartTexture = 16 * 5;

HeartParticle::HeartParticle(Level* level, float x, float y, float z, float xa, float ya, float za)
    : super(level, x, y, z, 0, 0, 0) {
    xd *= 0.01f;
    yd *= 0.01f;
    zd *= 0.01f;
    yd += 0.1f;
    size *= 0.75f * 2;
    oSize = size;
    lifetime = 16;
    noPhysics = false;
    tex = HeartTexture;
}

void HeartParticle::tick() {
    xo = x;
    yo = y;
    zo = z;

    if (age++ >= lifetime) remove();

    move(xd, yd, zd);
    if (y == yo) {
        xd *= 1.1f;
        zd *= 1.1f;
    }
    xd *= 0.86f;
    yd *= 0.86f;
    zd *= 0.86f;

    if (onGround) {
        xd *= 0.7f;
        zd *= 0.7f;
    }
}

// Grows from a dot over the first two ticks
void HeartParticle::render(Tesselator& t, float a, float xa, float ya, float za, float xa2, float za2) {
    const float grown = Mth::clamp((age + a) / lifetime * 32, 0.0f, 1.0f);
    size = oSize * grown;
    super::render(t, a, xa, ya, za, xa2, za2);
}
