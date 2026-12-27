#include <doctest/doctest.h>

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "MobArena.h"
#include "TestFolder.h"
#include "server/HostWorld.h"
#include "server/WorldHost.h"
#include "server/access/WorldAccess.h"
#include "world/Difficulty.h"
#include "world/entity/player/Player.h"
#include "world/level/storage/LevelData.h"

// The pages of a world that is being played

namespace {

class TestHost : public WorldHost
{
public:
    explicit TestHost(MobArena& arena) : arena(arena) {}

    Player* add(const std::string& name, PlayerRole role, int clientId = 0) {
        Player* player = arena.addPlayer(100.5f + 2 * static_cast<float>(roles.size()), 100.5f);
        player->name = name;
        player->clientId = clientId;
        roles[player] = role;
        return player;
    }

    int getMaxPlayers() const override { return 5; }
    WorldPlayer describe(const Player& player) const override {
        WorldPlayer result{player.entityId, player.name, roles.at(&player), player.ownGameType};
        result.isSelf = result.role == PlayerRole::Host;
        return result;
    }
    void updateGameType(Player& player) override { player.setCreative(player.getGameType() == GameType::Creative); }
    void sendInventory(Player& player) override { events += "items " + player.name + ';'; }
    void disconnect(Player& player, DisconnectReason reason) override {
        events += (reason == DisconnectReason::Banned ? "banned " : "kicked ") + player.name + ';';
        arena.removePlayer(&player);
    }
    void askOperatorPassword(Player& player) override { events += "ask " + player.name + ';'; }
    void sayAsServer(const std::string& text) override { events += "say " + text + ';'; }
    void tellGuests() override { isTold = true; }

    std::string takeEvents() { return std::exchange(events, ""); }

    std::map<const Player*, PlayerRole> roles;
    bool isTold = false;

private:
    MobArena& arena;
    std::string events;
};

struct Hosted {
    MobArena arena;
    TestFolder folder;
    WorldAccess access{folder.path, 10};
    TestHost host{arena};
    HostWorld world{arena.level, access, host};
};

WorldPlayer get(const WorldPlayers& players, const std::string& name) {
    for (const WorldPlayer& player : players.getPlayers())
        if (player.name == name) return player;
    FAIL("no such player");
    return {};
}

} // namespace

TEST_CASE("The host changes the world that is being played") {
    Hosted hosted;
    HostWorld& world = hosted.world;
    Player* self = hosted.host.add("Host", PlayerRole::Host);
    Player* guest = hosted.host.add("Igor", PlayerRole::Guest, 10);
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

    const int id = guest->entityId;
    world.setPlayerGameType(id, GameType::Undefined);
    CHECK(guest->isCreative());
    world.act(PlayerAction::ClearInventory, id);
    CHECK(hosted.host.takeEvents() == "items Igor;");

    CHECK_FALSE(world.can(PlayerAction::MakeOperator, get(world, "Igor")));
    world.setPassword(HostPassword::Operator, "secret");
    world.act(PlayerAction::MakeOperator, id);
    CHECK(hosted.access.isOperator("igor"));
    CHECK(hosted.host.takeEvents() == "ask Igor;");
    CHECK_FALSE(world.can(PlayerAction::Kick, get(world, "Host")));

    // By the name, while the player is here
    world.ban("IGOR");
    CHECK(hosted.host.takeEvents() == "banned Igor;");
    CHECK(hosted.access.bans.has("Other", 10));
    CHECK(world.getPlayers().size() == 1);
    world.unban("Igor");
    CHECK(world.getBans().empty());
}
