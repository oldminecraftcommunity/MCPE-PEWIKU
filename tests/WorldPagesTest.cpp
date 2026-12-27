#include <doctest/doctest.h>

#include <string>

#include "MobArena.h"
#include "server/HostWorld.h"
#include "server/WorldHost.h"
#include "world/Difficulty.h"
#include "world/level/storage/LevelData.h"

// The pages of a world that is being played

namespace {

class TestHost : public WorldHost
{
public:
    void sayAsServer(const std::string& text) override { said += text + ';'; }
    void tellGuests() override { isTold = true; }

    std::string said;
    bool isTold = false;
};

} // namespace

TEST_CASE("The host changes the world that is being played") {
    MobArena arena;
    TestHost host;
    HostWorld world(arena.level, host);

    world.setDifficulty(Difficulty::HARD);
    CHECK(arena.level.difficulty == Difficulty::HARD);
    CHECK(world.getDifficulty() == Difficulty::HARD);
    CHECK(host.isTold);
    world.setRule(WorldRule::PlayerCombat, false);
    CHECK(arena.level.adventureSettings.noPvP);
    world.setRule(WorldRule::DayCycle, false);
    CHECK(world.countChangedRules() == 2);
    world.resetRules();
    CHECK(world.countChangedRules() == 0);
    CHECK_FALSE(arena.level.adventureSettings.noPvP);
    world.say("  hello\n");
    CHECK(host.said == "hello;");
}
