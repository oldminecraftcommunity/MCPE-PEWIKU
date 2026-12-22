#ifndef NET_MINECRAFT_CLIENT_PARTICLE__Particle_H__
#define NET_MINECRAFT_CLIENT_PARTICLE__Particle_H__

//package net.minecraft.client.particle;

#include "../renderer/Tesselator.h"
#include "../../world/entity/Entity.h"
#include "../../world/level/Level.h"
#include "ParticleEngine.h"

class CompoundTag;

class Particle: public Entity {
	typedef Entity super;

public:
	static float xOff, yOff, zOff;
	static Vec3 viewDir;

    Particle(Level* level, float x, float y, float z, float xa, float ya, float za);

	virtual ~Particle() {}

    Particle* setPower(float power);
    Particle* scale(float scale);

    virtual void tick();
    virtual void render(Tesselator& t, float a, float xa, float ya, float za, float xa2, float za2);

    virtual int getParticleTexture();

    int getLifetime() const { return lifetime; }
    void setLifetime(int lifetime) { this->lifetime = lifetime; }

    virtual void addAdditonalSaveData(CompoundTag* entityTag) {}
    virtual void readAdditionalSaveData(CompoundTag* tag) {}

	virtual int getEntityTypeId() const { return 0; }

protected:
	// Particles neither fall hard nor float
	void checkFallDamage(float ya, bool onGround) {}

    void renderQuad(Tesselator& t, float a, float xa, float ya, float za, float xa2, float za2, float u0, float u1, float v0, float v1);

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
