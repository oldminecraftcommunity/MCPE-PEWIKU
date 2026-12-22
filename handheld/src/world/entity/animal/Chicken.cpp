#include "Chicken.h"

#include "../ai/goal/GoalSelector.h"
#include "../ai/goal/MountPathingGoal.h"
#include "../../item/Item.h"
#include "../../item/ItemInstance.h"
#include "../../level/Level.h"
#include "../../../nbt/CompoundTag.h"

// A hen lays an egg every 5 to 10 minutes
static const int EggTimeMin = 6000;

Chicken::Chicken( Level* level )
:   super(level),
	flap(0),
	flapSpeed(0),
	oFlapSpeed(0),
	oFlap(0),
	flapping(1),
	eggTime(0),
	chickenJockey(false)
{
	entityRendererId = ER_CHICKEN_RENDERER;

	textureName = "mob/chicken.png";
	setAdultSize(0.3f, 0.7f);
	attributes.movementSpeed.setBase(0.25f);
	walkAnimFactor = 1.8f;
	resetEggTime();

	addAnimalGoals(1.5f, 1.0f, 1.0f);
	goalSelector->addGoal(RiderGoalPriority, new MountPathingGoal(this, 1.0f, true));
}

int Chicken::getEntityTypeId() const
{
	return MobTypes::Chicken;
}

int Chicken::getMaxHealth()
{
	return 4;
}

void Chicken::aiStep()
{
	super::aiStep();
	updateFlap();
	if (!level->isClientSide) layEggs();
}

void Chicken::updateFlap()
{
	oFlap = flap;
	oFlapSpeed = flapSpeed;

	flapSpeed += (onGround ? -1 : 4) * 0.3f;
	if (flapSpeed < 0) flapSpeed = 0;
	if (flapSpeed > 1) flapSpeed = 1;

	if (!onGround && flapping < 1) flapping = 1;
	flapping *= 0.9f;

	// It flutters down, except in water
	if (!onGround && yd < 0 && !isInWater()) {
		yd *= 0.6f;
	}

	flap += flapping * 2;
}

void Chicken::layEggs()
{
	if (isBaby() || chickenJockey || --eggTime > 0) return;
	level->playSound(this, "mob.chicken.plop", 1.0f, (random.nextFloat() - random.nextFloat()) * 0.2f + 1.0f);
	spawnAtLocation(Item::egg->id, 1);
	resetEggTime();
}

void Chicken::resetEggTime()
{
	eggTime = random.nextInt(EggTimeMin) + EggTimeMin;
}

bool Chicken::isFood(const ItemInstance* item)
{
	return item->getItem() && item->getItem()->isSeed();
}

bool Chicken::isChickenJockey() const
{
	return chickenJockey;
}

void Chicken::setChickenJockey(bool jockey)
{
	chickenJockey = jockey;
}

// The rider sits a little forward, facing where the chicken faces
void Chicken::positionRider(Entity& rider)
{
	const float bodyRot = yBodyRot * Mth::DEGRAD;
	rider.setPos(x + 0.1f * Mth::sin(bodyRot), y + bbHeight * 0.5f + rider.getRidingHeight(), z - 0.1f * Mth::cos(bodyRot));
	if (!rider.isMob()) return;
	Mob& mob = (Mob&) rider;
	mob.yBodyRot = yBodyRot;
	mob.yBodyRotO = yBodyRotO;
}

void Chicken::addAdditonalSaveData( CompoundTag* tag )
{
	super::addAdditonalSaveData(tag);
	tag->putBoolean("IsChickenJockey", chickenJockey);
}

void Chicken::readAdditionalSaveData( CompoundTag* tag )
{
	super::readAdditionalSaveData(tag);
	chickenJockey = tag->getBoolean("IsChickenJockey");
}

void Chicken::causeFallDamage( float distance )
{
}

const char* Chicken::getAmbientSound()
{
	return "mob.chicken";
}

std::string Chicken::getHurtSound()
{
	return "mob.chickenhurt";
}

std::string Chicken::getDeathSound()
{	
	return "mob.chickenhurt";
}

void Chicken::dropDeathLoot( /*bool wasKilledByPlayer, int playerBonusLevel*/ )
{
	//// drop some feathers
	int count = random.nextInt(3);// + random.nextInt(1 + playerBonusLevel);
	for (int i = 0; i < count; i++) {
		spawnAtLocation(Item::feather->id, 1);
	}
	//// and some meat
	if (isOnFire()) spawnAtLocation(Item::chicken_cooked->id, 1);
	else spawnAtLocation(Item::chicken_raw->id, 1);
}
