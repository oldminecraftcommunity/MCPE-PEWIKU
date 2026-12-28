#ifndef NET_MINECRAFT_CLIENT_PARTICLE__Particle_H__
#define NET_MINECRAFT_CLIENT_PARTICLE__Particle_H__

//package net.minecraft.client.particle;

#include "../renderer/PlaceLight.h"
#include "../renderer/LightTexture.h"
#include "../renderer/Tesselator.h"
#include "../../world/entity/Entity.h"
#include "../../world/level/Level.h"
#include "ParticleEngine.h"

class CompoundTag;

class Particle : public Entity
{
    using super = Entity;

public:
    static float xOff, yOff, zOff;
    static Vec3 viewDir;

    Particle(Level* level, float x, float y, float z, float xa, float ya, float za);

    ~Particle() override = default;

    Particle* setPower(float power);
    Particle* scale(float scale);

    void tick() override;
    virtual void render(Tesselator& t, float a, float xa, float ya, float za, float xa2, float za2);

    virtual int getParticleTexture();

    int getLifetime() const { return lifetime; }
    void setLifetime(int lifetime) { this->lifetime = lifetime; }

    void addAdditonalSaveData(CompoundTag& entityTag) override {}
    void readAdditionalSaveData(const CompoundTag& tag) override {}

    int getEntityTypeId() const override { return 0; }

protected:
    // Particles neither fall hard nor float
    void checkFallDamage(float ya, bool onGround) override {}

    void renderQuad(
        Tesselator& t, float a, float xa, float ya, float za, float xa2, float za2, float u0, float u1, float v0,
        float v1
    );

    // With that of the lamps in hands
    LightTexture::Color getLightColor() { return getPlaceLight(getLight(), Vec3(x, y, z)); }

    int tex;
    float uo, vo;
    int age;
    int lifetime;
    float size;
    float gravity;
    float rCol, gCol, bCol;
    // How far the quad is moved along the view direction; negative is towards the camera
    float viewOffset;
};

#endif /*NET_MINECRAFT_CLIENT_PARTICLE__Particle_H__*/
