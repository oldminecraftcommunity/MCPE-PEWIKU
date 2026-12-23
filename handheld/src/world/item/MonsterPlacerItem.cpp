#include "MonsterPlacerItem.h"

#include "ItemInstance.h"
#include "../Facing.h"
#include "../entity/EntityTypes.h"
#include "../entity/MobFactory.h"
#include "../entity/player/Player.h"
#include "../level/Level.h"
#include "../level/MobSpawner.h"
#include "../level/tile/Tile.h"
#include "../phys/AABB.h"
#include "../phys/Vec3.h"
#include "../../util/Mth.h"

const MonsterPlacerItem::Egg MonsterPlacerItem::Eggs[] = {
    {MobTypes::Chicken, "Chicken"},   {MobTypes::Cow, "Cow"},       {MobTypes::Pig, "Pig"},
    {MobTypes::Sheep, "Sheep"},       {MobTypes::Zombie, "Zombie"}, {MobTypes::Creeper, "Creeper"},
    {MobTypes::Skeleton, "Skeleton"}, {MobTypes::Spider, "Spider"}, {MobTypes::PigZombie, "PigZombie"},
};
const int MonsterPlacerItem::NumEggs = sizeof(Eggs) / sizeof(Eggs[0]);

constexpr int IconRow = 13;
constexpr float BabyAnimalChance = 0.05f;

// A mob that does not fit where the egg hit steps toward the player, a block at a time
static void moveOutOfBlocks(Level* level, Mob& mob, const Vec3& player) {
    const Vec3 toPlayer = player - Vec3(mob.x, mob.y, mob.z);
    const float distance = toPlayer.length();
    if (distance <= 0) return;

    const Vec3 step = toPlayer * (1 / distance);
    AABB box = mob.bb;
    float steps = 0;
    while (steps < distance && !level->getCubes(&mob, box).empty()) {
        box = box.cloneMove(step.x, step.y, step.z);
        steps += 1;
    }
    mob.moveTo(mob.x + step.x * steps, mob.y + step.y * steps, mob.z + step.z * steps, mob.yRot, mob.xRot);
}

MonsterPlacerItem::MonsterPlacerItem(int id) : super(id) {
    setStackedByData(true);
    setMaxDamage(0);
}

int MonsterPlacerItem::findEgg(int mobType) {
    for (int i = 0; i < NumEggs; ++i)
        if (Eggs[i].mobType == mobType) return i;
    return -1;
}

int MonsterPlacerItem::getIcon(int auxValue) {
    return Mth::Max(findEgg(auxValue), 0) + IconRow * 16;
}

std::string MonsterPlacerItem::getDescriptionId(const ItemInstance* instance) const {
    const int egg = Mth::Max(findEgg(instance->getAuxValue()), 0);
    return super::getDescriptionId() + ".entity." + Eggs[egg].name;
}

bool MonsterPlacerItem::useOn(
    ItemInstance* itemInstance, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY,
    float clickZ
) {
    // The host spawns the mob; a guest only uses up its egg
    if (!level->isClientSide) {
        // On a fence the mob stands on its top
        const bool onFence = face == Facing::UP && level->getTile(x, y, z) == Tile::fence->id;
        const Vec3 pos(
            x + Facing::STEP_X[face] + 0.5f, y + Facing::STEP_Y[face] + (onFence ? 0.5f : 0.0f),
            z + Facing::STEP_Z[face] + 0.5f
        );
        if (!spawnMobAt(level, itemInstance->getAuxValue(), pos, Vec3(player->x, player->y, player->z))) return false;
    }
    if (!player->abilities.instabuild) itemInstance->count--;
    return true;
}

Mob* MonsterPlacerItem::spawnMobAt(Level* level, int mobType, const Vec3& pos, const Vec3& player) {
    if (findEgg(mobType) < 0) return nullptr;
    Mob* mob = MobFactory::CreateMob(mobType, level);
    if (!mob) return nullptr;

    mob->moveTo(pos.x, pos.y, pos.z, Mth::random() * 360, 0);
    moveOutOfBlocks(level, *mob, player);
    MobSpawner::makeBabyMob(mob, BabyAnimalChance);
    MobFactory::AddNewMob(level, mob);
    mob->setPersistent();
    return mob;
}
