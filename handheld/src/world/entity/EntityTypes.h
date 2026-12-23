#ifndef NET_MINECRAFT_WORLD_ENTITY__EntityTypes_H__
#define NET_MINECRAFT_WORLD_ENTITY__EntityTypes_H__

#include "../../util/Mth.h"

//? 3 bits ?
class BaseTypes
{
public:
    static constexpr int Entity = 1;
    static constexpr int Item = 2;
};

//? 4 bits ?
class EntityTypes
{
public:
    /*
    static constexpr int Mob        = 1;
    static constexpr int Particle   = 2;
    static constexpr int ItemEntity = 3;
    */

    // Forgive me, but I'm not sure I have time to finish my RTTI
    // implementation -> this. Mobs up to 63, rest on top of that
    static constexpr int IdItemEntity = 64;

    static constexpr int IdPrimedTnt = 65;
    static constexpr int IdFallingTile = 66;

    static constexpr int IdArrow = 80;
    static constexpr int IdSnowball = 81;
    static constexpr int IdThrownEgg = 82;
    static constexpr int IdPainting = 83;
};

// For now; mobs 0-63
// Those constants are unfortunately the same "type" as EntityTypes
// @todo: fix something nicer (but keep the IDs)
class MobTypes
{
public:
    static constexpr int BaseEnemy = 1;
    static constexpr int BaseCreature = 2;
    static constexpr int BaseWaterCreature = 3;

    static constexpr int Chicken = 10;
    static constexpr int Cow = 11;
    static constexpr int Pig = 12;
    static constexpr int Sheep = 13;

    static constexpr int Zombie = 32;
    static constexpr int Creeper = 33;
    static constexpr int Skeleton = 34;
    static constexpr int Spider = 35;
    static constexpr int PigZombie = 36;
};

struct ParticleType {
    enum Id {
        none,
        bubble,
        crit,
        smoke,
        explode,
        flame,
        lava,
        largesmoke,
        reddust,
        iconcrack,
        snowballpoof,
        largeexplode,
        hugeexplosion,
        splash,
        dripWater,
        dripLava,
        // The tile in data, its data in the bits above 8
        blockdust
    };
};

#define PARTICLETYPE(x) ((void)ParticleType::x, #x)

//
//
//
/*
class ClassTree {
public:
    static bool isEntityType(int type, int entityType) {
        return getBaseType(type) == BaseTypes::Entity? getSubType(1, type) == entityType : false;
    }
    static bool isBaseType(int type, int baseType) {
        return getBaseType(type) == getBaseType(baseType);
    }
    static int getBaseType(int type) {
        return getSubType(0, type);
    }
    static int getSubType(int subTypeIndex, int type) {
        return type & (0xff << (subTypeIndex << 3));
    }
    static bool isSameTypeUpTo(int a, int b, int hierarchy) {
        if (hierarchy < 0) hierarchy = Mth::Min(getHierarchyLevel(a), getHierarchyLevel(b));
        for (int i = 0; i <= hierarchy; ++i)
            if (getSubType(i, a) != getSubType(i, b)) return false;
        return true;
    }
    static int getHierarchyLevel(int type) {
        if (type & 0xff) {
            if (type & 0xff00) {
                if (type & 0xff0000) {
                    if (type & 0xff000000) return 3;
                    return 2;
                }
                return 1;
            }
            return 0;
        }
        return -1;
    }
    static int createBaseType(int type) {
        return _create(type);
    }
    static int createEntityType(int type) {
        return _create(BaseTypes::Entity, type);
    }
    static int createMobType(int type) {
        return _create(BaseTypes::Entity, EntityTypes::Mob, type);
    }
    static int _create(int base, int a = 0, int b = 0, int c = 0) {
        return base | (a << 8) | (b << 16) | (c << 24);
    }
};

*/

#endif /*NET_MINECRAFT_WORLD_ENTITY__EntityTypes_H__*/
