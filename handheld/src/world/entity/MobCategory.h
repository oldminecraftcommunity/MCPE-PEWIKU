#ifndef NET_MINECRAFT_WORLD_ENTITY__MobCategory_H__
#define NET_MINECRAFT_WORLD_ENTITY__MobCategory_H__

//package net.minecraft.world.entity;

#include "../../platform/log.h"

class Entity;
class Material;

class MobCategory
{
public:
	static void initMobCategories();

    //
    static const MobCategory monster;
    static const MobCategory creature;
    static const MobCategory waterCreature;
	static constexpr int numValues = 3;
	static const MobCategory* const values[numValues];

    int getBaseClassId() const {
        return _baseClassId;
    }

	bool contains(const Entity& entity) const;

	// The 0.11 cap for 50 chunks around a player, on the surface or underground
	int getSpawnCap(bool surface) const {
		return surface ? _surfaceCap : _undergroundCap;
	}

    const Material* getSpawnPositionMaterial() const {
        return _spawnPositionMaterial;
    }

    bool isFriendly() const {
        return _isFriendly;
    }

private:
    const int _baseClassId;
	const int _surfaceCap;
	const int _undergroundCap;
    mutable const Material* _spawnPositionMaterial;
    const bool _isFriendly;

    MobCategory(int baseClassId, int surfaceCap, int undergroundCap, bool isFriendly)
    :   _baseClassId(baseClassId),
		_surfaceCap(surfaceCap),
		_undergroundCap(undergroundCap),
		_spawnPositionMaterial(nullptr),
        _isFriendly(isFriendly)
    {}

	void setMaterial(const Material* material) const {
		_spawnPositionMaterial = material;
	}
};

#endif /*NET_MINECRAFT_WORLD_ENTITY__MobCategory_H__*/
