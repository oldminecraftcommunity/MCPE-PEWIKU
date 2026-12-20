#ifndef NET_MINECRAFT_WORLD_ENTITY__DamageSource_H__
#define NET_MINECRAFT_WORLD_ENTITY__DamageSource_H__

class Entity;

enum class DamageCause {
	// Damage known only by its amount, as told by the server
	Override,
	Contact,
	EntityAttack,
	Projectile,
	Suffocation,
	Fall,
	// Standing in fire or lava
	Fire,
	// Burning after leaving the fire
	FireTick,
	Lava,
	Drowning,
	BlockExplosion,
	EntityExplosion,
	Void
};

// Why an entity takes damage, and who dealt it, if anyone.
class DamageSource
{
public:
	explicit DamageSource(DamageCause cause, Entity* entity = nullptr);

	DamageCause getCause() const { return cause; }
	Entity* getEntity() const { return entity; }

	bool bypassesArmor() const;

private:
	DamageCause cause;
	Entity* entity;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY__DamageSource_H__*/
