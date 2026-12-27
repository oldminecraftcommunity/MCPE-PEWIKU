#include "EatTileGoal.h"

#include "../PathNavigation.h"
#include "../../EntityEvent.h"
#include "../../animal/Sheep.h"
#include "../../../level/Level.h"
#include "../../../level/TilePos.h"
#include "../../../level/tile/LevelEvent.h"
#include "../../../level/tile/TallGrass.h"
#include "../../../level/tile/Tile.h"

constexpr int EatAnimationTicks = 40;
// The tick of the animation at which the grass goes
constexpr int BiteTick = 4;

EatTileGoal::EatTileGoal(Sheep* sheep) : sheep(sheep), eatAnimationTick(0) {
    setRequiredControlFlags(Control::MoveControlFlag | Control::LookControlFlag | Control::JumpControlFlag);
}

bool EatTileGoal::canUse() {
    if (sheep->level->random.nextInt(sheep->isBaby() ? 50 : 1000) != 0) return false;
    const TilePos pos(Mth::floor(sheep->x), Mth::floor(sheep->y), Mth::floor(sheep->z));
    return isTallGrass(pos) || isGrass(pos.below());
}

bool EatTileGoal::canContinueToUse() {
    return eatAnimationTick > 0;
}

void EatTileGoal::start() {
    eatAnimationTick = EatAnimationTicks;
    sheep->level->broadcastEntityEvent(sheep, EntityEvent::EAT_GRASS);
    sheep->getNavigation()->stop();
}

void EatTileGoal::stop() {
    eatAnimationTick = 0;
}

void EatTileGoal::tick() {
    eatAnimationTick = Mth::Max(0, eatAnimationTick - 1);
    if (eatAnimationTick != BiteTick) return;

    const TilePos pos(Mth::floor(sheep->x), Mth::floor(sheep->y), Mth::floor(sheep->z));
    if (isTallGrass(pos))
        eat(pos, 0);
    else if (isGrass(pos.below()))
        eat(pos.below(), Tile::dirt->id);
}

int EatTileGoal::getEatAnimationTick() const {
    return eatAnimationTick;
}

bool EatTileGoal::isTallGrass(const TilePos& pos) {
    Level* level = sheep->level;
    return level->getTile(pos.x, pos.y, pos.z) == Tile::tallgrass->id &&
           level->getData(pos.x, pos.y, pos.z) == TallGrass::TALL_GRASS;
}

bool EatTileGoal::isGrass(const TilePos& pos) {
    return sheep->level->getTile(pos.x, pos.y, pos.z) == ((Tile*)Tile::grass)->id;
}

void EatTileGoal::eat(const TilePos& pos, int newTile) {
    Level* level = sheep->level;
    if (level->getRule(WorldRule::MobGriefing)) {
        const int eaten = level->getTile(pos.x, pos.y, pos.z) | level->getData(pos.x, pos.y, pos.z) << 12;
        level->levelEvent(nullptr, LevelEvent::PARTICLES_DESTROY_BLOCK, pos.x, pos.y, pos.z, eaten);
        level->setTile(pos.x, pos.y, pos.z, newTile);
    }
    sheep->ate();
}
