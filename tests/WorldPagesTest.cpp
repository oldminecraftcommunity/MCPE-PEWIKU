#include <doctest/doctest.h>

#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "MobArena.h"
#include "NoticeLanguage.h"
#include "TestFolder.h"
#include "client/multiplayer/GuestWorld.h"
#include "network/packet/PacketInclude.h"
#include "server/HostWorld.h"
#include "server/WorldHost.h"
#include "server/access/WorldAccess.h"
#include "world/Difficulty.h"
#include "world/entity/player/Player.h"
#include "world/entity/player/PlayerTags.h"
#include "world/level/storage/LevelData.h"
#include "world/level/storage/PlayerStorage.h"

// The pages of a world that is being played: the host's own ones and those of a guest

namespace {

class TestHost : public WorldHost
{
public:
    TestHost(MobArena& arena, const WorldAccess& access) : arena(arena), access(access) {}

    Player* add(const std::string& name, PlayerRole role, int clientId = 0) {
        Player* player = arena.addPlayer(100.5f + 2 * static_cast<float>(roles.size()), 100.5f);
        player->name = name;
        player->clientId = clientId;
        roles[player] = role;
        return player;
    }

    std::string getServerName() const override { return "Server"; }
    int getMaxPlayers() const override { return 5; }
    WorldPlayer describe(const Player& player) const override {
        WorldPlayer result{player.entityId, player.name, roles.at(&player), player.ownGameType};
        result.isSelf = result.role == PlayerRole::Host;
        result.needsPassword = result.role == PlayerRole::Guest && access.isOperator(player.name);
        return result;
    }
    void updateGameType(Player& player) override { player.setCreative(player.getGameType() == GameType::Creative); }
    void sendInventory(Player& player) override { events += "items " + player.name + ';'; }
    void disconnect(Player& player, DisconnectReason reason) override {
        events += (reason == DisconnectReason::Banned ? "banned " : "kicked ") + player.name + ';';
        arena.removePlayer(&player);
    }
    void updateOperatorQuestion(Player& player) override {
        if (describe(player).needsPassword) events += "ask " + player.name + ';';
    }
    std::vector<const Player*> getReaders() const override {
        std::vector<const Player*> readers(arena.level.players.begin(), arena.level.players.end());
        const auto isHost = [this](const Player* player) { return roles.at(player) == PlayerRole::Host; };
        if (std::ranges::none_of(readers, isHost)) readers.push_back(nullptr);
        return readers;
    }
    void tell(const Player* reader, const ChatLine& line) override {
        lines[reader ? reader->name : "window"] += ChatText::format(line) + ';';
    }
    void tell(const Player* reader, const WorldNotice& notice) override { tell(reader, notice.toChatLine()); }
    void tellGuests() override { isTold = true; }

    std::string takeEvents() { return std::exchange(events, ""); }
    std::map<std::string, std::string> takeLines() { return std::exchange(lines, {}); }

    std::map<const Player*, PlayerRole> roles;
    bool isTold = false;

private:
    MobArena& arena;
    const WorldAccess& access;
    std::string events;
    std::map<std::string, std::string> lines; // of the chat, by the readers
};

using Lines = std::map<std::string, std::string>;

struct Hosted {
    void setOperatorPassword(const std::string& text) {
        world.setPassword(HostPassword::Operator, text);
        access.passwords.finish();
        world.tick();
    }

    MobArena arena;
    TestFolder folder;
    WorldAccess access{folder.path, 10};
    TestHost host{arena, access};
    HostWorld world{arena.level, folder.path, access, host};
};

void save(const Hosted& hosted, int characterId, const std::string& name) {
    CompoundTag tag;
    tag.putString(PlayerTags::Name, name);
    PlayerStorage(hosted.folder.path).write(characterId, tag);
}

WorldPlayer get(const WorldPlayers& players, const std::string& name) {
    std::vector<WorldPlayer> all = players.getPlayers();
    const std::vector<WorldPlayer> away = players.getAwayPlayers();
    all.insert(all.end(), away.begin(), away.end());
    for (const WorldPlayer& player : all)
        if (player.name == name) return player;
    FAIL("no such player");
    return {};
}

// Brings the requests of a guest to the host through the bytes of the network
class RequestLine : public IRakNetInstance
{
public:
    RequestLine(HostWorld& world, const Player& from) : world(world), from(from) {}

    void send(Packet& packet) override {
        RakNet::BitStream stream;
        packet.write(&stream);
        RakNet::MessageID id;
        stream.Read(id);
        const std::unique_ptr<Packet> received(MinecraftPackets::createPacket(id));
        received->read(&stream);
        world.carryOut(dynamic_cast<WorldRequestPacket&>(*received).request, from);
        ++requests;
    }

    int requests = 0;

private:
    HostWorld& world;
    const Player& from;
};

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
    hosted.host.takeLines();
    world.say("  hello\n");
    CHECK(hosted.host.takeLines() == Lines{{"Host", "[server] Host: hello;"}, {"Igor", "[server] hello;"}});

    const int id = guest->entityId;
    world.setPlayerGameType(id, GameType::Undefined);
    CHECK(guest->isCreative());
    world.act(PlayerAction::ClearInventory, id);
    CHECK(hosted.host.takeEvents() == "items Igor;");

    CHECK_FALSE(world.can(PlayerAction::MakeOperator, get(world, "Igor")));
    world.setPassword(HostPassword::Operator, "secret");
    // Without waiting for the mark of the password
    world.act(PlayerAction::MakeOperator, id);
    CHECK(hosted.access.isOperator("igor"));
    CHECK(hosted.host.takeEvents() == "ask Igor;");
    CHECK_FALSE(world.can(PlayerAction::Kick, get(world, "Host")));

    // Without the password this is a guest, but the host has already decided
    CHECK(get(world, "Igor").role == PlayerRole::Guest);
    CHECK_FALSE(world.can(PlayerAction::MakeOperator, get(world, "Igor")));
    REQUIRE(world.can(PlayerAction::TakeOperator, get(world, "Igor")));
    world.act(PlayerAction::TakeOperator, id);
    CHECK_FALSE(hosted.access.isOperator("igor"));
    CHECK_FALSE(get(world, "Igor").isMadeOperator());
    world.act(PlayerAction::MakeOperator, id);
    CHECK(hosted.host.takeEvents() == "ask Igor;");

    hosted.setOperatorPassword("other");
    CHECK(hosted.host.takeEvents() == "ask Igor;");
    hosted.setOperatorPassword("other");
    CHECK(hosted.host.takeEvents().empty());
    hosted.host.isTold = false;
    hosted.setOperatorPassword("");
    CHECK(hosted.host.isTold);
    CHECK_FALSE(get(world, "Igor").isMadeOperator());

    // By the name, while the player is here
    world.ban("IGOR");
    CHECK(hosted.host.takeEvents() == "banned Igor;");
    CHECK(hosted.access.bans.has("Other", 10));
    CHECK(world.getPlayers().size() == 1);
    world.unban("Igor");
    CHECK(world.getBans().empty());
}

TEST_CASE("The host manages the guests who are away") {
    Hosted hosted;
    HostWorld& world = hosted.world;
    hosted.host.add("Host", PlayerRole::Host);
    Player* guest = hosted.host.add("Igor", PlayerRole::Guest, 10);
    guest->characterId = 10;
    save(hosted, 10, "Igor");
    save(hosted, 11, "Anya");
    hosted.setOperatorPassword("secret");

    REQUIRE(world.getAwayPlayers().size() == 1);
    const WorldPlayer anya = world.getAwayPlayers()[0];
    CHECK(anya.name == "Anya");
    CHECK(anya.isAway);
    CHECK_FALSE(world.can(PlayerAction::Kick, anya));
    CHECK_FALSE(world.can(PlayerAction::Delete, get(world, "Igor")));

    // This one leaves with the rights of an operator, and the host takes them away
    world.act(PlayerAction::MakeOperator, guest->entityId);
    world.guestLeaves(*guest);
    hosted.arena.removePlayer(guest);
    REQUIRE(world.getAwayPlayers().size() == 2);
    REQUIRE(world.can(PlayerAction::TakeOperator, get(world, "Igor")));
    world.act(PlayerAction::TakeOperator, get(world, "Igor").id);
    CHECK_FALSE(hosted.access.isOperator("Igor"));

    world.setPlayerGameType(anya.id, GameType::Creative);
    CHECK(get(world, "Anya").ownGameType == GameType::Creative);
    CHECK(PlayerTags::getGameType(*PlayerStorage(hosted.folder.path).read(11)) == GameType::Creative);
    hosted.host.isTold = false;
    world.act(PlayerAction::Ban, anya.id);
    CHECK(hosted.host.isTold);
    CHECK(get(world, "Anya").isBanned);
    CHECK(world.getBans().size() == 1);
    world.act(PlayerAction::Unban, anya.id);
    CHECK(world.getBans().empty());
    world.act(PlayerAction::Delete, anya.id);
    CHECK(world.getAwayPlayers().size() == 1);
    CHECK_FALSE(PlayerStorage(hosted.folder.path).read(11));
}

TEST_CASE("An operator sees the guests who are away, but does not delete them") {
    Hosted hosted;
    HostWorld& world = hosted.world;
    hosted.host.add("Host", PlayerRole::Host);
    Player* self = hosted.host.add("Igor", PlayerRole::Operator, 10);
    Player* guest = hosted.host.add("Anya", PlayerRole::Guest, 11);
    save(hosted, 20, "Away");
    save(hosted, 21, "Other");
    hosted.access.operators.add("Other");
    hosted.access.bans.add("Away");
    CHECK(world.getInfoFor(*guest).awayPlayers.empty());

    MobArena guestArena;
    RequestLine line(world, *self);
    GuestWorld view(guestArena.level, *self, line, "", 0);
    const auto receive = [&] {
        RakNet::BitStream stream;
        WorldInfoPacket(world.getInfoFor(*self)).write(&stream);
        RakNet::MessageID id;
        stream.Read(id);
        WorldInfoPacket packet;
        packet.read(&stream);
        view.receive(packet.info);
    };
    CHECK(view.getAwayPlayers().empty());
    receive();
    CHECK(view.getAwayPlayers() == world.getAwayPlayers());
    CHECK(get(view, "Away").isBanned);
    CHECK_FALSE(view.can(PlayerAction::Ban, get(view, "Away")));
    CHECK_FALSE(view.can(PlayerAction::Delete, get(view, "Away")));
    CHECK_FALSE(view.can(PlayerAction::Ban, get(view, "Other")));

    // A changed game may ask anyway
    view.act(PlayerAction::Delete, get(view, "Away").id);
    view.act(PlayerAction::MakeOperator, get(view, "Away").id);
    view.act(PlayerAction::Ban, get(view, "Other").id);
    view.setPlayerGameType(get(view, "Other").id, GameType::Creative);
    CHECK(world.getAwayPlayers() == view.getAwayPlayers());

    view.act(PlayerAction::Unban, get(view, "Away").id);
    view.setPlayerGameType(get(view, "Away").id, GameType::Creative);
    receive();
    CHECK_FALSE(get(view, "Away").isBanned);
    CHECK(get(view, "Away").ownGameType == GameType::Creative);
}

TEST_CASE("An operator changes the world through the host, another guest only looks") {
    Hosted hosted;
    HostWorld& world = hosted.world;
    hosted.host.add("Host", PlayerRole::Host);
    Player* self = hosted.host.add("Igor", PlayerRole::Operator, 10);
    Player* guest = hosted.host.add("Anya", PlayerRole::Guest, 11);
    hosted.host.add("Oleg", PlayerRole::Operator, 12);
    hosted.access.operators.add("Away");
    hosted.access.bans.add("Griefer");

    MobArena guestArena;
    RequestLine line(world, *self);
    GuestWorld view(guestArena.level, *self, line, "From the list", 4);
    const auto receive = [&] {
        // Only what goes over the network
        RakNet::BitStream stream;
        WorldInfoPacket(world.getInfoFor(*self)).write(&stream);
        RakNet::MessageID id;
        stream.Read(id);
        WorldInfoPacket packet;
        packet.read(&stream);
        view.receive(packet.info);
    };

    CHECK(view.getName() == "From the list");
    CHECK(view.getMaxPlayers() == 4);
    CHECK_FALSE(view.getDifficulty());
    CHECK(view.knows(WorldRule::PlayerCombat));
    CHECK_FALSE(view.knows(WorldRule::MobLoot));
    CHECK_FALSE(view.canEdit());
    view.setRule(WorldRule::MobLoot, false);
    CHECK(line.requests == 0);

    receive();
    CHECK(view.getName() == "Server");
    CHECK(view.getMaxPlayers() == 5);
    CHECK(view.knows(WorldRule::MobLoot));
    REQUIRE(view.canEdit());
    CHECK(view.getPlayers().size() == 4);
    CHECK(get(view, "Igor").isSelf);
    REQUIRE(view.getBans().size() == 1);
    CHECK(view.getBans()[0].date == world.getBans()[0].date);
    CHECK(world.getInfoFor(*guest).bans.empty());

    // Only the one who has to give the password hears about it
    hosted.setOperatorPassword("secret");
    hosted.access.operators.add("Anya");
    receive();
    CHECK_FALSE(get(view, "Anya").needsPassword);
    for (const WorldPlayer& player : world.getInfoFor(*guest).players)
        CHECK(player.needsPassword == (player.name == "Anya"));
    hosted.access.operators.remove("Anya");
    hosted.host.takeEvents();

    view.setRule(WorldRule::MobLoot, false);
    CHECK_FALSE(world.getRule(WorldRule::MobLoot));
    CHECK(view.getRule(WorldRule::MobLoot));
    receive();
    CHECK_FALSE(view.getRule(WorldRule::MobLoot));
    view.setGameType(GameType::Creative);
    CHECK(world.getGameType() == GameType::Creative);
    hosted.host.takeLines();
    view.say("hi");
    CHECK(hosted.host.takeLines().at("Host") == "[server] Igor: hi;");

    // Who may enter is up to the host
    CHECK_FALSE(view.canEditRule(WorldRule::PlayerPasswords));
    view.setRule(WorldRule::PlayerPasswords, true);
    CHECK_FALSE(world.getRule(WorldRule::PlayerPasswords));
    // And who reads the notices
    view.setNotices(NoticeTopic::World, NoticeLevel::Nobody);
    CHECK(world.getNotices(NoticeTopic::World) == NoticeLevel::Named);
    world.setNotices(NoticeTopic::World, NoticeLevel::Anonymous);
    receive();
    CHECK(view.getNotices(NoticeTopic::World) == NoticeLevel::Anonymous);

    CHECK(view.can(PlayerAction::Kick, get(view, "Anya")));
    CHECK_FALSE(view.can(PlayerAction::MakeOperator, get(view, "Anya")));
    CHECK_FALSE(view.can(PlayerAction::Kill, get(view, "Host")));
    CHECK_FALSE(view.can(PlayerAction::Kill, get(view, "Oleg")));
    CHECK(view.can(PlayerAction::ClearInventory, get(view, "Igor")));
    CHECK_FALSE(view.can(PlayerAction::Ban, get(view, "Igor")));
    // A changed game may ask anyway
    view.act(PlayerAction::Kick, get(view, "Oleg").id);
    view.act(PlayerAction::Ban, get(view, "Host").id);
    view.act(PlayerAction::MakeOperator, get(view, "Anya").id);
    view.act(static_cast<PlayerAction>(200), get(view, "Anya").id);
    view.setPlayerGameType(get(view, "Host").id, GameType::Survival);
    view.ban("Oleg");
    view.ban("away");
    CHECK(hosted.host.takeEvents().empty());
    CHECK(world.getBans().size() == 1);
    CHECK(get(world, "Host").ownGameType == GameType::Undefined);

    view.setPlayerGameType(get(view, "Anya").id, GameType::Survival);
    CHECK_FALSE(guest->isCreative());
    view.act(PlayerAction::Kick, get(view, "Anya").id);
    CHECK(hosted.host.takeEvents() == "kicked Anya;");
    view.unban("griefer");
    CHECK(world.getBans().empty());

    // The right is gone, but this guest does not know it yet
    hosted.host.roles[self] = PlayerRole::Guest;
    view.setDifficulty(Difficulty::PEACEFUL);
    CHECK(world.getDifficulty() != Difficulty::PEACEFUL);
}

TEST_CASE("The chat tells what the host and the operators do") {
    loadNoticeLanguage();
    Hosted hosted;
    HostWorld& world = hosted.world;
    TestHost& host = hosted.host;
    Player* self = host.add("Host", PlayerRole::Host);
    // Nobody else is there
    world.setRule(WorldRule::PlayerCombat, false);
    world.setPlayerGameType(self->entityId, GameType::Creative);
    CHECK(host.takeLines().empty());

    Player* oleg = host.add("Oleg", PlayerRole::Operator, 10);
    Player* igor = host.add("Igor", PlayerRole::Guest, 11);
    Player* anya = host.add("Anya", PlayerRole::Guest, 12);
    const auto ask = [&](WorldRequest::Kind kind, int id, int value) { world.carryOut({kind, id, value}, *oleg); };

    SUBCASE("the world") {
        world.setRule(WorldRule::PlayerCombat, true);
        const std::string named = "Host: combat - yes;";
        CHECK(host.takeLines() == Lines{{"Host", named}, {"Oleg", named}, {"Igor", named}, {"Anya", named}});
        // Nothing has changed
        world.setRule(WorldRule::PlayerCombat, true);
        world.setGameType(world.getGameType());
        world.setDifficulty(*world.getDifficulty());
        world.resetRules();
        CHECK(host.takeLines().empty());

        world.setNotices(NoticeTopic::World, NoticeLevel::Anonymous);
        ask(WorldRequest::Kind::SetDifficulty, 0, Difficulty::HARD);
        Lines lines = host.takeLines();
        CHECK(lines["Host"] == "Oleg: difficulty - hard;");
        CHECK(lines["Oleg"] == lines["Host"]);
        CHECK(lines["Anya"] == "Operator: difficulty - hard;");
        world.setRule(WorldRule::MobLoot, false);
        world.setRule(WorldRule::MobSpawning, false);
        host.takeLines();
        ask(WorldRequest::Kind::ResetRules, 0, 0);
        CHECK(host.takeLines()["Anya"] == "Operator: usual rules;");

        // The rules of entry and the settings of the notices themselves
        world.setRule(WorldRule::PlayerPasswords, true);
        world.setNotices(NoticeTopic::World, NoticeLevel::Nobody);
        world.setGameType(GameType::Creative);
        CHECK(host.takeLines().empty());
    }
    SUBCASE("the operators") {
        hosted.setOperatorPassword("secret");
        world.act(PlayerAction::MakeOperator, igor->entityId);
        Lines lines = host.takeLines();
        CHECK(lines["Anya"] == "Igor is an operator;");
        CHECK(lines["Igor"] == "You are an operator;");
        world.setNotices(NoticeTopic::World, NoticeLevel::Nobody);
        world.act(PlayerAction::TakeOperator, igor->entityId);
        CHECK(host.takeLines() == Lines{{"Igor", "You are no operator;"}});
    }
    SUBCASE("a player who leaves") {
        ask(WorldRequest::Kind::Act, igor->entityId, static_cast<int>(PlayerAction::Kick));
        const std::string named = "Oleg: Igor kicked;";
        CHECK(host.takeLines() == Lines{{"Host", named}, {"Oleg", named}, {"Anya", "Operator: Igor kicked;"}});

        // Each reads one line, those who may not know more see that the player is gone
        world.setNotices(NoticeTopic::Players, NoticeLevel::Operators);
        world.ban("anya");
        CHECK(host.takeLines() == Lines{{"Host", "Host: Anya banned;"}, {"Oleg", "Host: Anya banned;"}});
        world.unban("Anya");
        CHECK(host.takeLines()["Oleg"] == "Host: Anya unbanned;");
        world.unban("Anya");
        world.ban("Away");
        host.takeLines();
        world.ban("Away");
        CHECK(host.takeLines().empty());
        host.add("Yana", PlayerRole::Guest, 13);
        host.add("Zoya", PlayerRole::Guest, 14);
        world.ban("Yana");
        CHECK(host.takeLines()["Zoya"] == "Yana left;");
    }
    SUBCASE("things that only the player and the operators hear about") {
        world.setNotices(NoticeTopic::Players, NoticeLevel::Named);
        world.act(PlayerAction::ClearInventory, igor->entityId);
        CHECK(
            host.takeLines() == Lines{
                                    {"Host", "Host: items of Igor cleared;"},
                                    {"Oleg", "Host: items of Igor cleared;"},
                                    {"Igor", "Host: your items cleared;"}
                                }
        );
        world.act(PlayerAction::Kill, igor->entityId);
        Lines lines = host.takeLines();
        CHECK(lines["Oleg"] == "Host: Igor killed;");
        CHECK(lines["Igor"] == "Host: you are killed;");
        CHECK(lines["Anya"] == "Igor died;");
        // It is dead already
        world.act(PlayerAction::Kill, igor->entityId);
        CHECK(host.takeLines().empty());

        world.setRule(WorldRule::DeathMessages, false);
        host.takeLines();
        ask(WorldRequest::Kind::Act, oleg->entityId, static_cast<int>(PlayerAction::ClearInventory));
        ask(WorldRequest::Kind::Act, oleg->entityId, static_cast<int>(PlayerAction::Kill));
        CHECK(host.takeLines().empty());
    }
    SUBCASE("the mode of a player") {
        world.setPlayerGameType(igor->entityId, GameType::Creative);
        const std::string named = "Host: mode of Igor - creative;";
        const Lines expected = {{"Host", named}, {"Oleg", named}, {"Igor", "Operator: your mode - creative;"}};
        CHECK(host.takeLines() == expected);
        // The same one as in the world
        world.setGameType(GameType::Creative);
        host.takeLines();
        world.setPlayerGameType(igor->entityId, GameType::Undefined);
        CHECK(host.takeLines().empty());

        world.setNotices(NoticeTopic::Players, NoticeLevel::Named);
        ask(WorldRequest::Kind::SetPlayerGameType, oleg->entityId, GameType::Survival);
        const std::string own = "Mode of Oleg - survival;";
        CHECK(host.takeLines() == Lines{{"Host", own}, {"Igor", own}, {"Anya", own}});
    }
    SUBCASE("a banned device") {
        hosted.access.bans.add("Other name", 12);
        world.checkAccess(*igor);
        CHECK(host.takeLines().empty());
        world.checkAccess(*anya);
        CHECK(host.takeLines() == Lines{{"Host", "Anya left;"}, {"Oleg", "Anya left;"}, {"Igor", "Anya left;"}});
    }
}

TEST_CASE("The owner of a server changes the lists while it runs") {
    loadNoticeLanguage();
    Hosted hosted;
    hosted.host.add("Igor", PlayerRole::Guest, 10);
    hosted.host.add("Anya", PlayerRole::Guest, 11);
    hosted.setOperatorPassword("secret");
    hosted.folder.write("bans.txt", "2026-12-27 11 Other name\n");
    hosted.folder.write("operators.txt", "Igor\n");
    hosted.world.reload();
    CHECK(hosted.host.takeEvents() == "ask Igor;banned Anya;");
    Lines lines = hosted.host.takeLines();
    CHECK(lines["window"] == "[server]: Other name banned;Igor is an operator;Anya left;");
    CHECK(lines["Igor"] == "Operator: Other name banned;You are an operator;Anya left;");
    hosted.host.isTold = false;
    hosted.world.reload();
    CHECK_FALSE(hosted.host.isTold);
    CHECK(hosted.host.takeLines().empty());

    hosted.folder.write("bans.txt", "Igor\n");
    hosted.folder.write("operators.txt", "");
    hosted.world.reload();
    lines = hosted.host.takeLines();
    CHECK(lines["window"] == "[server]: Igor banned;[server]: Other name unbanned;Igor is no operator;");
    CHECK_FALSE(lines.contains("Igor"));
}

TEST_CASE("The owner of a server deletes the files of a guest while it runs") {
    Hosted hosted;
    const HostWorld& world = hosted.world;
    const PlayerStorage storage(hosted.folder.path);
    save(hosted, 10, "Igor");
    save(hosted, 11, "Anya");
    hosted.folder.write("players/12.dat", "damaged");
    hosted.world.reload();
    CHECK_FALSE(hosted.host.isTold);
    REQUIRE(world.getAwayPlayers().size() == 2);
    const int igor = get(world, "Igor").id;

    storage.remove(11);
    hosted.world.reload();
    CHECK(std::exchange(hosted.host.isTold, false));
    REQUIRE(world.getAwayPlayers().size() == 1);
    CHECK(world.getAwayPlayers()[0].id == igor);
    hosted.world.reload();
    CHECK_FALSE(hosted.host.isTold);

    // A file can also be put back
    save(hosted, 11, "Anya");
    hosted.world.reload();
    CHECK(hosted.host.isTold);
    CHECK(world.getAwayPlayers().size() == 2);
}
