#include <doctest/doctest.h>

#include "SharedConstants.h"
#include "TestWorld.h"
#include "network/RakNetInstance.h"
#include "server/ServerLevel.h"
#include "world/Difficulty.h"
#include "world/entity/EntityTypes.h"
#include "world/entity/monster/Zombie.h"
#include "world/entity/player/Player.h"
#include "world/level/LevelSettings.h"
#include "world/level/storage/MemoryLevelStorage.h"

namespace {

const long MIDNIGHT = 14400;

// A survival world with one player at the spawn point
struct SurvivalWorld {
    SurvivalWorld()
        : level(&storage, "difficulty", LevelSettings(1, GameType::Survival), SharedConstants::GeneratorVersion) {
        level.raknetInstance = &network;
        generateWorld(level);
        player = new Player(&level, false);
        level.addEntity(player);
        level.setTime(MIDNIGHT);
    }

    void tick(int count) {
        for (int i = 0; i < count; ++i) {
            level.tickEntities();
            level.tick();
        }
    }

    int enemies() { return level.countInstanceOfBaseType(MobTypes::BaseEnemy); }

    int damageFromZombie(int difficulty, int damage) {
        Zombie zombie(&level);
        level.difficulty = difficulty;
        player->invulnerableTime = 0;
        player->health = Player::MAX_HEALTH;
        player->hurt(DamageSource(DamageCause::EntityAttack, &zombie), damage);
        return Player::MAX_HEALTH - player->health;
    }

    MemoryLevelStorage storage;
    RakNetInstance network;
    ServerLevel level;
    Player* player;
};

} // namespace

TEST_CASE("Difficulty decides on enemies and their damage") {
    initWorldStatics();
    SurvivalWorld world;

    world.player->abilities.invulnerable = true;
    world.level.difficulty = Difficulty::HARD;
    world.tick(60 * SharedConstants::TicksPerSecond);
    CHECK(world.enemies() > 0);

    world.level.difficulty = Difficulty::PEACEFUL;
    world.tick(60 * SharedConstants::TicksPerSecond);
    CHECK(world.enemies() == 0);

    world.player->abilities.invulnerable = false;
    CHECK(world.damageFromZombie(Difficulty::PEACEFUL, 6) == 0);
    CHECK(world.damageFromZombie(Difficulty::EASY, 6) == 3);
    CHECK(world.damageFromZombie(Difficulty::NORMAL, 6) == 6);
    CHECK(world.damageFromZombie(Difficulty::HARD, 6) == 9);
    CHECK(world.damageFromZombie(Difficulty::NIGHTMARE, 6) == 12);
}
