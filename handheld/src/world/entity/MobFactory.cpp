#include "MobFactory.h"

#include "../level/Level.h"

void MobFactory::AddNewMob(Level* level, Mob* mob) {
    level->addEntity(mob);
    mob->finalizeMobSpawn();
}

Mob* MobFactory::SpawnMob(int mobType, Level* level, float x, float y, float z, float yRot) {
    Mob* mob = CreateMob(mobType, level);
    if (!mob) return nullptr;
    mob->moveTo(x, y, z, yRot, 0);
    AddNewMob(level, mob);
    return mob;
}
