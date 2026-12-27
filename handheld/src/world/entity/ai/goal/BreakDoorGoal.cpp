#include "BreakDoorGoal.h"

#include "../../Mob.h"
#include "../../../Difficulty.h"
#include "../../../level/Level.h"
#include "../../../level/tile/DoorTile.h"
#include "../../../level/tile/LevelEvent.h"
#include "../../../../SharedConstants.h"

constexpr int DoorBreakTime = 12 * SharedConstants::TicksPerSecond;
constexpr int CrackTime = DoorBreakTime / 10;

BreakDoorGoal::BreakDoorGoal(Mob* mob) : super(mob), breakTime(0) {}

bool BreakDoorGoal::canUse() {
    if (!mob->level->getRule(WorldRule::MobGriefing) || !super::canUse()) return false;
    return !doorTile->isOpen(mob->level, doorX, doorY, doorZ);
}

bool BreakDoorGoal::canContinueToUse() {
    if (breakTime > DoorBreakTime) return false;
    if (doorTile->isOpen(mob->level, doorX, doorY, doorZ)) return false;
    return mob->distanceToSqr((float)doorX, (float)doorY, (float)doorZ) < 2 * 2;
}

void BreakDoorGoal::start() {
    super::start();
    breakTime = 0;
}

void BreakDoorGoal::tick() {
    super::tick();
    if (mob->level->random.nextInt(20) == 0) doorEvent(LevelEvent::SOUND_ZOMBIE_WOODEN_DOOR, 0);
    if (breakTime % CrackTime == 0 && breakTime < DoorBreakTime)
        doorEvent(LevelEvent::TILE_CRACKS, breakTime / CrackTime);
    if (++breakTime == DoorBreakTime && Difficulty::getDanger(mob->level->difficulty) == Difficulty::HARD) breakDoor();
}

void BreakDoorGoal::breakDoor() {
    const int doorId = doorTile->id;
    mob->level->setTile(doorX, doorY, doorZ, 0);
    doorEvent(LevelEvent::SOUND_ZOMBIE_DOOR_CRASH, 0);
    doorEvent(LevelEvent::PARTICLES_DESTROY_BLOCK, doorId);
}

void BreakDoorGoal::doorEvent(int type, int data) {
    mob->level->levelEvent(nullptr, type, doorX, doorY, doorZ, data);
}
