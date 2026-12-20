#include "Skeleton.h"
#include "../projectile/Arrow.h"

Skeleton::Skeleton( Level* level )
:   super(level),
	bow(Item::bow, 1),
	fireCheckTick(0)
{
	entityRendererId = ER_SKELETON_RENDERER;
	this->textureName = "mob/skeleton.png";
}

int Skeleton::getMaxHealth() {
	return 10; // 15
}

void Skeleton::aiStep() {
	if ((++fireCheckTick & 1) && level->isDay() && !level->isClientSide) {
		const float br = getBrightness(1) - level->skyDarken / (float) Level::MAX_BRIGHTNESS;
		if (br > 0.5f && !isOnFire() && level->canSeeSky(Mth::floor(x), Mth::floor(y), Mth::floor(z))) {
			setOnFire(8);
		}
	}

	super::aiStep();
}

int Skeleton::getDeathLoot() {
	return Item::arrow->id;
}

ItemInstance* Skeleton::getCarriedItem() {
	return &bow;
}

int Skeleton::getEntityTypeId() const {
	return MobTypes::Skeleton;
}

const char* Skeleton::getAmbientSound() {
	return "mob.skeleton";
}

std::string Skeleton::getHurtSound() {
	return "mob.skeletonhurt";
}

std::string Skeleton::getDeathSound() {
	return "mob.skeletonhurt";
}

void Skeleton::checkHurtTarget( Entity* target, float d ) {
	if (d < 10) {
		float xd = target->x - x;
		float zd = target->z - z;

		if (attackTime == 0) {
			Arrow* arrow = new Arrow(level, this, 1);
			//                arrow.y += 1.4f;

			float yd = (target->y + target->getHeadHeight() - 0.7f) - arrow->y;

			float yo = Mth::sqrt(xd * xd + zd * zd) * 0.2f;

			level->playSound(this, "random.bow", 1.0f, 1 / (random.nextFloat() * 0.4f + 0.8f));
			level->addEntity(arrow);

			arrow->shoot(xd, yd + yo, zd, 1.60f, 32);
			attackTime = SharedConstants::TicksPerSecond * 3;
		}
		yRot = (float) (std::atan2(zd, xd) * Mth::RADDEG) - 90;

		holdGround = true;
	}
}

void Skeleton::dropDeathLoot( /*bool wasKilledByPlayer, int playerBonusLevel*/ ) {
	// drop some arrows
	int count = random.nextInt(3 /*+ playerBonusLevel*/);
	for (int i = 0; i < count; i++) {
		spawnAtLocation(Item::arrow->id, 1);
	}
	// and some bones
	count = random.nextInt(3 /*+ playerBonusLevel*/);
	for (int i = 0; i < count; i++) {
		spawnAtLocation(Item::bone->id, 1);
	}
}

int Skeleton::getUseDuration() {
	return attackTime;
}

/*@Override*/
//     MobType getMobType() {
//         return MobType.UNDEAD;
//     }
