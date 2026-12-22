#include "EntityTypes.h"
#include "MobCategory.h"
#include "Entity.h"
#include "../level/material/Material.h"


const MobCategory MobCategory::monster(
    MobTypes::BaseEnemy,
    20,
	30,
    false);

	//

const MobCategory MobCategory::creature(
    MobTypes::BaseCreature,
    10,
	0,
    true);

    //

const MobCategory MobCategory::waterCreature(
    MobTypes::BaseWaterCreature,
    3,
	0,
    true);

//
// Init an array with all defined MobCategory'ies
//
const MobCategory* const MobCategory::values[numValues] = {
	&MobCategory::monster,
	&MobCategory::creature,
	&MobCategory::waterCreature
};

/*static*/
void MobCategory::initMobCategories() {
	monster.setMaterial(Material::air);
	creature.setMaterial(Material::air);
	waterCreature.setMaterial(Material::water);
}

bool MobCategory::contains(const Entity& entity) const {
	return entity.getCreatureBaseType() == _baseClassId;
}
