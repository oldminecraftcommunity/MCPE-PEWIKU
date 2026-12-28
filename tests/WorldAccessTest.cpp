#include <doctest/doctest.h>

#include <filesystem>
#include <span>
#include <string>
#include <vector>

#include "TestFolder.h"
#include "network/password/PasswordMark.h"
#include "server/access/WorldAccess.h"
#include "util/Sha256.h"
#include "util/StringUtils.h"
#include "world/Difficulty.h"
#include "world/entity/player/PlayerTags.h"
#include "world/settings/NewWorld.h"
#include "world/settings/SavedGuests.h"
#include "world/settings/SavedWorld.h"

namespace {

std::span<const unsigned char> bytesOf(const std::string& text) {
    return {reinterpret_cast<const unsigned char*>(text.data()), text.size()};
}

std::string hex(const Sha256::Hash& hash) {
    return Util::toHex(hash);
}

} // namespace

TEST_CASE("Names are compared without the case") {
    CHECK(Util::foldCase("Steve 12") == "steve 12");
    CHECK(
        Util::foldCase("\xd0\x98\xd0\x93\xd0\x9e\xd0\xa0\xd0\xac \xd0\x81\xd0\x84") ==
        "\xd0\xb8\xd0\xb3\xd0\xbe\xd1\x80\xd1\x8c \xd1\x91\xd1\x94"
    );
    // Broken bytes stay
    CHECK(Util::foldCase("a\xff") == "a\xff");
}

TEST_CASE("SHA-256, HMAC and PBKDF2 give the results of their standards") {
    CHECK(hex(Sha256::of(bytesOf("abc"))) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(hex(Sha256::of(bytesOf(""))) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    Sha256 million;
    for (int i = 0; i < 1000; ++i)
        million.add(bytesOf(std::string(1000, 'a')));
    CHECK(hex(million.finish()) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
    CHECK(
        hex(HmacSha256(bytesOf("Jefe")).of(bytesOf("what do ya want for nothing?"))) ==
        "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843"
    );
    CHECK(
        hex(deriveKey("password", bytesOf("salt"), 4096)) ==
        "c5e478d59288c841aa530db6845c4c8d962893a001ce4e11a4963873aa98134a"
    );
}

TEST_CASE("The proof of a password is the one of RFC 7677") {
    PasswordMark::Salt salt;
    CHECK_FALSE(Util::fromHex("5b6d99689d12358eeca04b141236fa8", salt));
    CHECK_FALSE(Util::fromHex("5b6d99689d12358eeca04b141236fa8x", salt));
    REQUIRE(Util::fromHex("5b6d99689d12358eeca04b141236fa81", salt));
    const PasswordMark::Key key = PasswordMark::makeKey("pencil", salt, 4096);
    const std::string message =
        "n=user,r=rOprNGfwEbeRWgbNEkqO,"
        "r=rOprNGfwEbeRWgbNEkqO%hvYDpWUa2RaTCAfuxFIlj)hNlF$k0,s=W22ZaJ0SNY7soEsUEjb6gQ==,i=4096,"
        "c=biws,r=rOprNGfwEbeRWgbNEkqO%hvYDpWUa2RaTCAfuxFIlj)hNlF$k0";
    const PasswordMark::Key proof = PasswordMark::prove(key, bytesOf(message));
    CHECK(hex(proof) == "747cdb65aa56224e2352137e52d7bdcad6a0f738df30782caa69a2cfb0277554");

    const PasswordMark mark(salt, 4096, PasswordMark::makeMark(key));
    CHECK(mark.check(proof, bytesOf(message)));
    CHECK_FALSE(mark.check(proof, bytesOf(message + "1")));
    CHECK_FALSE(mark.check(PasswordMark::prove(PasswordMark::makeNonce(), bytesOf(message)), bytesOf(message)));
    CHECK(mark.isOf("pencil"));
    CHECK_FALSE(mark.isOf("Pencil"));
}

TEST_CASE("A ban works by the name and by the device") {
    const TestFolder folder;
    BanList bans(folder.path);
    bans.add("Steve", 1234);
    bans.add("Alex");
    CHECK(bans.has("sTEVE", 1));
    CHECK(bans.has("Other", 1234));
    CHECK_FALSE(bans.has("Other", 1));
    // A game of an old version may not tell its number
    CHECK_FALSE(bans.has("Other", 0));

    BanList loaded(folder.path);
    REQUIRE(loaded.getPlayers().size() == 2);
    CHECK(loaded.has("Other", 1234));
    CHECK(loaded.getPlayers()[1].name == "Alex");
    CHECK(loaded.getPlayers()[1].date.ok());
    loaded.remove("steve");
    CHECK_FALSE(loaded.has("Steve", 1234));
    CHECK(BanList(folder.path).getPlayers().size() == 1);
}

TEST_CASE("The owner of a server writes the lists by hand") {
    const TestFolder folder;
    WorldAccess access(folder.path, 10);
    folder.write(
        "bans.txt", "\xef\xbb\xbf# Not welcome\r\n\r\n  Some One \r\n2026-02-31 5 Two\r\n2026-02-28 5 Three 3\r\n"
    );
    folder.write("operators.txt", "Steve\nAlex\n");
    CHECK(access.bans.getPlayers().empty());
    access.reload();
    const std::vector<BannedPlayer> bans = access.bans.getPlayers();
    REQUIRE(bans.size() == 3);
    CHECK(bans[0].name == "Some One");
    CHECK_FALSE(bans[0].date.ok());
    CHECK(bans[1].name == "2026-02-31 5 Two");
    CHECK(bans[2].name == "Three 3");
    CHECK(access.bans.has("", 5));

    // A change of the game keeps the rest of the file
    access.bans.add("Four", 6);
    CHECK(folder.read("bans.txt").starts_with("# Not welcome\nSome One\n2026-02-31 5 Two\n2026-02-28 5 Three 3\n"));

    CHECK(access.operators.has("steve"));
    CHECK_FALSE(access.isOperator("steve"));
    access.passwords.set(HostPassword::Operator, "secret");
    CHECK(access.isOperator("steve"));

    std::filesystem::remove(folder.path + "/operators.txt");
    access.reload();
    CHECK(access.operators.isEmpty());
}

TEST_CASE("The book keeps marks of passwords and the characters of nicks") {
    const TestFolder folder;
    PasswordBook book(folder.path, 10);
    book.set(HostPassword::Server, "door");
    CHECK(book.has(HostPassword::Server));
    book.finish();
    CHECK(book.update());
    CHECK_FALSE(book.update());
    REQUIRE(book.get(HostPassword::Server));
    const PasswordMark::Key mark = book.get(HostPassword::Server)->mark;
    const PasswordMark nickMark = PasswordMark(PasswordMark::makeSalt(), 1000, PasswordMark::makeNonce());
    book.setNick("Igor Two", nickMark, -77);

    PasswordBook loaded(folder.path, 20);
    CHECK(folder.read("passwords.txt").find("door") == std::string::npos);
    // The owner starts the server with the same password again
    loaded.set(HostPassword::Server, "door");
    loaded.finish();
    CHECK_FALSE(loaded.update());
    CHECK(loaded.get(HostPassword::Server)->mark == mark);
    loaded.set(HostPassword::Server, "a mistake");
    loaded.set(HostPassword::Server, "window");
    CHECK(loaded.get(HostPassword::Server)->mark == mark);
    loaded.finish();
    CHECK(loaded.update());
    CHECK(loaded.get(HostPassword::Server)->isOf("window"));
    loaded.set(HostPassword::Server, "too late");
    loaded.set(HostPassword::Server, "");
    CHECK_FALSE(loaded.has(HostPassword::Server));
    loaded.finish();
    CHECK(loaded.update());
    CHECK_FALSE(loaded.has(HostPassword::Server));

    REQUIRE(loaded.hasNick("IGOR two"));
    CHECK(loaded.getNickMark("Igor Two")->mark == nickMark.mark);
    CHECK(loaded.getNickMark("Igor Two")->iterations == 1000);
    CHECK(loaded.getCharacterId("Igor Two") == -77);
    CHECK(loaded.getNick(-77) == "Igor Two");

    loaded.forget("Igor Two");
    const PasswordBook forgotten(folder.path);
    CHECK_FALSE(forgotten.hasNick("Igor Two"));
    CHECK(forgotten.getCharacterId("Igor Two") == -77);
}

TEST_CASE("A password is kept when the world is closed right after it was set") {
    const TestFolder folder;
    PasswordBook(folder.path, 10).set(HostPassword::Operator, "secret");
    const PasswordBook book(folder.path);
    REQUIRE(book.get(HostPassword::Operator));
    CHECK(book.get(HostPassword::Operator)->isOf("secret"));
}

TEST_CASE("The passwords of a new world wait for its folder") {
    NewWorld form;
    form.setPassword(HostPassword::Operator, "a mistake");
    form.setPassword(HostPassword::Operator, "");
    form.setPassword(HostPassword::Server, "secret");
    CHECK(form.hasPassword(HostPassword::Server));
    CHECK_FALSE(form.hasPassword(HostPassword::Operator));

    const TestFolder folder;
    form.savePasswords(folder.path);
    const PasswordBook book(folder.path);
    REQUIRE(book.get(HostPassword::Server));
    CHECK(book.get(HostPassword::Server)->isOf("secret"));
    CHECK_FALSE(book.has(HostPassword::Operator));
}

TEST_CASE("The pages of a closed world change its files") {
    const TestFolder folder;
    OneWorld worlds(folder.path);
    CHECK_FALSE(SavedWorld(worlds, "world", Difficulty::EASY).canEdit());

    CompoundTag host;
    host.putString(PlayerTags::Name, "Host");
    LevelData data(LevelSettings(5, GameType::Survival), "Old name");
    data.setLoadedPlayerTag(host);
    worlds.setLevelData("world", data);
    CompoundTag guest;
    ListTag items;
    items.add(CompoundTag());
    guest.put(PlayerTags::Inventory, items);
    guest.putString(PlayerTags::Name, "Guest");
    PlayerStorage(folder.path).write(42, guest);
    // Saved by an older version
    PlayerStorage(folder.path).write(43, CompoundTag());

    SavedWorld world(worlds, "world", Difficulty::EASY);
    REQUIRE(world.canEdit());
    CHECK(world.getDifficulty() == Difficulty::EASY);
    std::vector<WorldPlayer> players = world.getPlayers();
    REQUIRE(players.size() == 3);
    CHECK(players[0].role == PlayerRole::Host);
    CHECK(players[0].isSelf);
    CHECK(players[1].name == "Guest");
    CHECK(players[2].name.empty());
    CHECK_FALSE(world.can(PlayerAction::Ban, players[0]));
    CHECK_FALSE(world.can(PlayerAction::Delete, players[0]));
    CHECK_FALSE(world.can(PlayerAction::Kill, players[1]));
    CHECK_FALSE(world.can(PlayerAction::Kick, players[1]));
    CHECK_FALSE(world.can(PlayerAction::MakeOperator, players[1]));

    const int id = players[1].id;
    world.setName("New name");
    world.setPlayerGameType(players[0].id, GameType::Creative);
    world.setRule(WorldRule::KeepInventory, true);
    world.setPlayerGameType(id, GameType::Creative);
    world.act(PlayerAction::ClearInventory, id);
    world.act(PlayerAction::Ban, id);
    world.ban("Someone");
    world.setPassword(HostPassword::Operator, "secret");
    world.act(PlayerAction::MakeOperator, id);
    CHECK_FALSE(world.can(PlayerAction::MakeOperator, world.getPlayers()[2]));

    SavedWorld again(worlds, "world", Difficulty::HARD);
    CHECK(again.getName() == "New name");
    CHECK(again.getSeed() == 5);
    CHECK(again.getDifficulty() == Difficulty::EASY);
    CHECK(again.getRule(WorldRule::KeepInventory));
    players = again.getPlayers();
    CHECK(players[0].ownGameType == GameType::Creative);
    CHECK(players[0].name == "Host");
    CHECK(players[1].ownGameType == GameType::Creative);
    CHECK(players[1].role == PlayerRole::Operator);
    CHECK(players[1].isBanned);
    CHECK_FALSE(players[2].isBanned);
    CHECK(PlayerStorage(folder.path).read(42)->getList(PlayerTags::Inventory).size() == 0);
    REQUIRE(again.getBans().size() == 2);
    CHECK(BanList(folder.path).has("Other", 42));

    again.setPlayerGameType(players[1].id, GameType::Undefined);
    CHECK(PlayerTags::getGameType(*PlayerStorage(folder.path).read(42)) == GameType::Undefined);
    again.act(PlayerAction::TakeOperator, players[1].id);
    CHECK_FALSE(OperatorList(folder.path).has("Guest"));
    CHECK_FALSE(again.can(PlayerAction::Ban, again.getPlayers()[1]));
    again.act(PlayerAction::Unban, players[1].id);
    CHECK_FALSE(BanList(folder.path).has("Other", 42));
    CHECK(again.getBans().size() == 1);
}

TEST_CASE("A deleted guest leaves nothing but its ban") {
    const TestFolder folder;
    const PlayerStorage storage(folder.path);
    const auto save = [&](int characterId, const std::string& name) {
        CompoundTag tag;
        tag.putString(PlayerTags::Name, name);
        storage.write(characterId, tag);
        // The second time leaves a backup
        storage.write(characterId, tag);
    };
    save(42, "Igor");
    save(43, "Anya");
    save(44, "igor");

    WorldAccess access(folder.path, 10);
    access.passwords.setNick("Igor", PasswordMark::make("secret", 10), 42);
    access.operators.add("Igor");
    access.bans.add("Igor", 42);
    SavedGuests guests(folder.path, access);
    const auto find = [&](const std::string& name) {
        for (const WorldPlayer& player : guests.getPlayers())
            if (player.name == name) return player.id;
        return 0;
    };
    REQUIRE(guests.getPlayers().size() == 3);
    CHECK(guests.getPlayers()[0].name == "Anya");

    const int id = find("Igor");
    guests.act(PlayerAction::Delete, id);
    CHECK(guests.getPlayers().size() == 2);
    CHECK_FALSE(storage.read(42));
    CHECK(storage.getIds() == std::vector<int>{43, 44});
    CHECK_FALSE(PasswordBook(folder.path).hasNick("Igor"));
    CHECK(BanList(folder.path).has("Igor", 0));
    // Another device still has this name
    CHECK(OperatorList(folder.path).has("Igor"));
    guests.act(PlayerAction::Delete, find("igor"));
    CHECK_FALSE(OperatorList(folder.path).has("Igor"));

    // Nobody is there any more
    guests.act(PlayerAction::Ban, id);
    guests.setGameType(id, GameType::Creative);
    CHECK(access.bans.getPlayers().size() == 1);
    CHECK(storage.getIds() == std::vector<int>{43});
}
