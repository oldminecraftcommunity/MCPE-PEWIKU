#include "Skeleton.h"

#include "../ai/goal/FleeSunGoal.h"
#include "../ai/goal/FloatGoal.h"
#include "../ai/goal/GoalSelector.h"
#include "../ai/goal/LookAtPlayerGoal.h"
#include "../ai/goal/RandomLookAroundGoal.h"
#include "../ai/goal/RandomStrollGoal.h"
#include "../ai/goal/RestrictSunGoal.h"
#include "../ai/goal/WeaponAttackGoal.h"
#include "../ai/goal/target/HurtByTargetGoal.h"
#include "../ai/goal/target/NearestAttackableTargetGoal.h"
#include "../../item/Item.h"
#include "../../level/Level.h"

static const float SwordChance = 0.05f;
static const float IronSwordShare = 0.25f;

Skeleton::Skeleton(Level* level)
:	super(level)
{
	entityRendererId = ER_SKELETON_RENDERER;
	textureName = "mob/skeleton.png";
	setSize(0.6f, 1.95f);
	attributes.movementSpeed.setBase(0.25f);
	walkAnimFactor = 1.6f;
	setStartingWeapon(ItemInstance(Item::bow, 1));

	goalSelector->addGoal(1, new FloatGoal(this));
	goalSelector->addGoal(2, new RestrictSunGoal(this));
	goalSelector->addGoal(3, new FleeSunGoal(this, 1.0f));
	goalSelector->addGoal(4, new WeaponAttackGoal(this, 1.0f, true));
	goalSelector->addGoal(5, new RandomStrollGoal(this, 1.0f));
	goalSelector->addGoal(6, new LookAtPlayerGoal(this, 8, 0.02f));
	goalSelector->addGoal(6, new RandomLookAroundGoal(this));

	targetSelector->addGoal(1, new HurtByTargetGoal(this, false));
	targetSelector->addGoal(2, new NearestAttackableTargetGoal(this, 0, true));
}

int Skeleton::getMaxHealth()
{
	return 20;
}

int Skeleton::getEntityTypeId() const
{
	return MobTypes::Skeleton;
}

void Skeleton::aiStep()
{
	burnInDaylight();
	super::aiStep();
}

// On a spider the body faces where the spider does
void Skeleton::rideTick()
{
	super::rideTick();
	if (isRiding() && getRiding()->isMob()) yBodyRot = ((Mob*) getRiding())->yBodyRot;
}

// It sits lower than a zombie would
float Skeleton::getRidingHeight()
{
	return super::getRidingHeight() - 0.5f;
}

void Skeleton::playStepSound(int xt, int yt, int zt, int t)
{
	super::playStepSound(xt, yt, zt, t);
	level->playSound(this, "mob.skeleton.step", 1, 1);
}

void Skeleton::determineStartingGear()
{
	super::determineStartingGear();
	if (random.nextFloat() >= SwordChance) return;
	setStartingWeapon(ItemInstance(random.nextFloat() < IronSwordShare ? Item::sword_iron : Item::sword_stone, 1));
}

int Skeleton::getDeathLoot()
{
	return Item::arrow->id;
}

void Skeleton::dropDeathLoot()
{
	int count = random.nextInt(3);
	for (int i = 0; i < count; i++) spawnAtLocation(Item::arrow->id, 1);
	count = random.nextInt(3);
	for (int i = 0; i < count; i++) spawnAtLocation(Item::bone->id, 1);
}

const char* Skeleton::getAmbientSound()
{
	return "mob.skeleton";
}

std::string Skeleton::getHurtSound()
{
	return "mob.skeletonhurt";
}

std::string Skeleton::getDeathSound()
{
	return "mob.skeletondeath";
}
