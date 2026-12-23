#include "PigZombie.h"

#include "PigZombieGoals.h"
#include "../ai/goal/GoalSelector.h"
#include "../ai/goal/target/NearestAttackableTargetGoal.h"
#include "../DamageSource.h"
#include "../../Difficulty.h"
#include "../../item/Item.h"
#include "../../level/Level.h"

constexpr float AlertRadius = 12;

PigZombie::PigZombie(Level* level) : super(level, false), playAngrySoundIn(0) {
    textureName = "mob/pigzombie.png";
    setStartingWeapon(ItemInstance(Item::sword_gold, 1));
    fireImmune = true;
    attackDamage = 5;

    targetSelector->addGoal(1, new PigZombieHurtByOtherGoal(this));
    // In 0.12 only an angry pig zombie looks for players
    targetSelector->addGoal(2, new NearestAttackableTargetGoal(this, 0, true));
}

int PigZombie::getEntityTypeId() const {
    return MobTypes::PigZombie;
}

void PigZombie::tick() {
    if (playAngrySoundIn > 0 && --playAngrySoundIn == 0) {
        const float pitch = ((random.nextFloat() - random.nextFloat()) * 0.2f + 1.0f) * 1.8f;
        level->playSound(this, "mob.zombiepig.zpigangry", getSoundVolume() * 2, pitch);
    }
    super::tick();
}

bool PigZombie::canSpawn() {
    return level->difficulty > Difficulty::PEACEFUL && level->isUnobstructed(bb) && level->getCubes(this, bb).empty();
}

bool PigZombie::hurt(const DamageSource& source, int dmg) {
    Entity* attacker = source.getAttacker();
    if (attacker != nullptr && attacker->isPlayer()) {
        EntityList nearby;
        level->getEntitiesOfType(MobTypes::PigZombie, bb.grow(AlertRadius, AlertRadius, AlertRadius), nearby);
        for (Entity* other : nearby)
            ((PigZombie*)other)->alert((Mob*)attacker);
    }
    return super::hurt(source, dmg);
}

void PigZombie::alert(Mob* attacker) {
    setLastHurtByMob(attacker);
    playAngrySoundIn = random.nextInt(40);
}

bool PigZombie::interact(Player* player) {
    return false;
}

void PigZombie::determineStartingGear() {
    HumanoidMonster::determineStartingGear();
}

const char* PigZombie::getAmbientSound() {
    return "mob.zombiepig.zpig";
}

std::string PigZombie::getHurtSound() {
    return "mob.zombiepig.zpighurt";
}

std::string PigZombie::getDeathSound() {
    return "mob.zombiepig.zpigdeath";
}

void PigZombie::dropDeathLoot() {
    const int count = random.nextInt(2);
    for (int i = 0; i < count; ++i)
        spawnAtLocation(Item::goldIngot->id, 1);
}

int PigZombie::getDeathLoot() {
    return 0;
}
