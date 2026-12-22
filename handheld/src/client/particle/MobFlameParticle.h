#ifndef NET_MINECRAFT_CLIENT_PARTICLE__MobFlameParticle_H__
#define NET_MINECRAFT_CLIENT_PARTICLE__MobFlameParticle_H__

#include "Particle.h"

// A flame that rises over a burning entity, drawn from the frames of fire_atlas.png
class MobFlameParticle: public Particle
{
	typedef Particle super;
public:
	MobFlameParticle(Level* level, float x, float y, float z);

	void setEntity(Entity* e);

	void tick() override;
	void render(Tesselator& t, float a, float xa, float ya, float za, float xa2, float za2) override;
	int getParticleTexture() override;
	CellLight getLight() override;

private:
	static const int FRAMES = 32;

	int entityId;
	float xOffset, yOffset, zOffset;
	float rise;
};

#endif /*NET_MINECRAFT_CLIENT_PARTICLE__MobFlameParticle_H__*/
