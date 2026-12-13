#ifndef NET_MINECRAFT_WORLD_ENTITY__MobFactory_H__
#define NET_MINECRAFT_WORLD_ENTITY__MobFactory_H__

#include "EntityTypes.h"
#include "animal/AnimalInclude.h"
#include "monster/MonsterInclude.h"

class MobFactory {
public:
    static Mob* CreateMob(int mobType, Level* level) {
		//LOGI("Trying to create a mob with type: %d!\n", mobType);

		Mob* mob = NULL;
		switch(mobType) {
			// Animals
		case MobTypes::Chicken:
			mob = new Chicken(level);
			break;
		case MobTypes::Cow:
			mob = new Cow(level);
			break;
			case MobTypes::Pig:
				mob = new Pig(level);
				break;
			case MobTypes::Sheep:
				mob = new Sheep(level);
				break;

			// Monsters
			case MobTypes::Creeper:
				mob = new Creeper(level);
				break;
			case MobTypes::Zombie:
				mob = new Zombie(level);
				break;
			case MobTypes::Skeleton:
				mob = new Skeleton(level);
				break;
			case MobTypes::Spider:
				mob = new Spider(level);
				break;
			case MobTypes::PigZombie:
				mob = new PigZombie(level);
				break;
			default:
                LOGE("Unknown mob type requested: %d\n", mobType);
                break;
        }

		if (mob) {
			mob->health = mob->getMaxHealth();
		}
		return mob;
    }
};

#endif /*NET_MINECRAFT_WORLD_ENTITY__MobFactory_H__*/
