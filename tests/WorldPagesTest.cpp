#include <doctest/doctest.h>

#include <string>
#include <utility>
#include <vector>

#include "MobArena.h"
#include "server/HostWorld.h"
#include "server/WorldHost.h"
#include "world/Difficulty.h"
#include "world/entity/player/Player.h"
#include "world/level/storage/LevelData.h"

// The pages of a world that is being played

namespace {

class TestHost : public WorldHost
{
public:
    explicit TestHost(MobArena& arena) : arena(arena) {}

    Player* add(const std::string& name) {
        Player* player = arena.addPlayer(100.5f + 2 * static_cast<float>(arena.level.players.size()), 100.5f);
        player->name = name;
        return player;
    }

    int getMaxPlayers() const override { return 5; }
    WorldPlayer describe(const Player& player) const override {
        return {player.entityId, player.name, player.ownGameType, player.name == "Host"};
    }
    void updateGameType(Player& player) override { player.setCreative(player.getGameType() == GameType::Creative); }
    void sayAsServer(const std::string& text) override { events += "say " + text + ';'; }
    void tellGuests() override { isTold = true; }

    std::string takeEvents() { return std::exchange(events, ""); }

    bool isTold = false;

private:
    MobArena& arena;
    std::string events;
};

struct Hosted {
    MobArena arena;
    TestHost host{arena};
    HostWorld world{arena.level, host};
};

} // namespace

TEST_CASE("The host changes the world that is being played") {
    Hosted hosted;
    HostWorld& world = hosted.world;
    Player* self = hosted.host.add("Host");
    Player* guest = hosted.host.add("Igor");
    guest->ownGameType = GameType::Survival;

    world.setGameType(GameType::Creative);
    CHECK(self->isCreative());
    CHECK_FALSE(guest->isCreative());
    CHECK(hosted.host.isTold);
    world.setDifficulty(Difficulty::HARD);
    CHECK(hosted.arena.level.difficulty == Difficulty::HARD);
    CHECK(world.getDifficulty() == Difficulty::HARD);
    world.setRule(WorldRule::PlayerCombat, false);
    CHECK(hosted.arena.level.adventureSettings.noPvP);
    world.setRule(WorldRule::DayCycle, false);
    CHECK(world.countChangedRules() == 2);
    world.resetRules();
    CHECK(world.countChangedRules() == 0);
    CHECK_FALSE(hosted.arena.level.adventureSettings.noPvP);
    world.say("  hello\n");
    CHECK(hosted.host.takeEvents() == "say hello;");

    world.setPlayerGameType(guest->entityId, GameType::Undefined);
    CHECK(guest->isCreative());
    CHECK(world.getPlayers().size() == 2);
}
