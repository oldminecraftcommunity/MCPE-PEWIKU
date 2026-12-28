#include <doctest/doctest.h>

#include <optional>
#include <string>
#include <thread>

#include "TestFolder.h"
#include "network/password/PasswordPrompt.h"
#include "server/access/EntryCheck.h"
#include "world/level/rules/WorldRules.h"

namespace {

constexpr int FewIterations = 10;

// A device with the game and the player in front of it
class Device
{
public:
    Device(const TestFolder& folder, int clientId)
        : clientId(clientId),
          prompt(folder.path + "/keys" + std::to_string(clientId), [this](const PasswordAnswer& made) {
              answer = made;
          }) {}

    /// Types the password in every window that appears
    void open(EntryCheck& check, const std::string& password) {
        windows = 0;
        while (check.getState() == EntryCheck::State::Asking) {
            answer.reset();
            prompt.ask(check.getQuestion());
            if (prompt.isOpen()) {
                ++windows;
                enter(password);
            }
            REQUIRE(answer);
            check.answer(*answer);
        }
    }

    void enter(const std::string& password) {
        prompt.enter(password);
        while (prompt.isCounting()) {
            std::this_thread::yield();
            prompt.tick();
        }
    }

    const int clientId;
    int windows = 0;
    std::optional<PasswordAnswer> answer;
    PasswordPrompt prompt;
};

struct World {
    EntryCheck enter(const std::string& name, int clientId, bool canAnswer = true) {
        return EntryCheck(access, rules, "Host", {name, clientId, canAnswer});
    }
    EntryCheck enter(const std::string& name, Device& device, const std::string& password) {
        EntryCheck check = enter(name, device.clientId);
        device.open(check, password);
        return check;
    }
    void setRule(WorldRule rule) { rules.set(rule, true, GameType::Survival); }
    void setPassword(HostPassword password, const std::string& text) {
        access.passwords.set(password, text);
        access.passwords.finish();
    }
    bool isOperator(const EntryCheck& check) const { return access.isOperatorPassword(check.getOperatorSalt()); }

    TestFolder folder;
    WorldAccess access{folder.path, FewIterations};
    WorldRules rules;
};

bool isRefused(const EntryCheck& check, DisconnectReason reason) {
    return check.getState() == EntryCheck::State::Refused && check.getReason() == reason;
}

bool isPassed(const EntryCheck& check) {
    return check.getState() == EntryCheck::State::Passed;
}

} // namespace

TEST_CASE("Without the rules of passwords everyone enters at once") {
    World world;
    const EntryCheck old = world.enter("Steve", 7, false);
    CHECK(isPassed(old));
    CHECK(old.getCharacterId() == 7);
    CHECK_FALSE(old.getOperatorSalt());
    // The host too: guests could always have the same names
    CHECK(isPassed(world.enter("Host", 8)));

    // A rule without a password opens the door
    world.setRule(WorldRule::ServerPassword);
    CHECK(isPassed(world.enter("Steve", 7, false)));

    world.access.bans.add("Griefer", 9);
    CHECK(isRefused(world.enter("griefer", 1), DisconnectReason::Banned));
    CHECK(isRefused(world.enter("Other", 9), DisconnectReason::Banned));
    CHECK(isRefused(world.enter("[Server] 1", 1), DisconnectReason::NameTaken));
}

TEST_CASE("The first one under a nick makes up its password and keeps the nick") {
    World world;
    world.setRule(WorldRule::PlayerPasswords);
    Device phone(world.folder, 10), computer(world.folder, 20);

    EntryCheck first = world.enter("Igor", phone.clientId);
    CHECK(first.getQuestion().lock == PasswordLock::Nick);
    CHECK(first.getQuestion().isNew);
    phone.open(first, "cat");
    REQUIRE(isPassed(first));
    CHECK(phone.windows == 1);
    // What the phone had here before the passwords
    CHECK(first.getCharacterId() == 10);

    CHECK(isPassed(world.enter("Igor", phone, "not asked")));
    CHECK(phone.windows == 0);

    CHECK(isRefused(world.enter("igor", computer, "dog"), DisconnectReason::WrongPassword));
    CHECK(computer.windows == EntryCheck::MaxTries);
    const EntryCheck same = world.enter("igor", computer, "cat");
    REQUIRE(isPassed(same));
    CHECK(computer.windows == 1);
    CHECK(same.getCharacterId() == 10);

    // The character of the phone belongs to Igor now
    const EntryCheck second = world.enter("Anya", phone, "fish");
    REQUIRE(isPassed(second));
    CHECK(second.getCharacterId() != 10);
    CHECK(world.enter("Anya", computer, "fish").getCharacterId() == second.getCharacterId());

    CHECK(isRefused(world.enter("HOST", 30), DisconnectReason::NameTaken));

    SUBCASE("MCPE 0.8.1 takes only what is free") {
        const EntryCheck free = world.enter("Steve", 30, false);
        CHECK(isPassed(free));
        CHECK(free.getCharacterId() == 30);
        CHECK(isRefused(world.enter("Igor", 30, false), DisconnectReason::OldClient));
        // The number of a device is no secret
        CHECK(isRefused(world.enter("Steve", 10, false), DisconnectReason::OldClient));
    }
    SUBCASE("a forgotten password") {
        world.access.passwords.forget("Igor");
        const EntryCheck again = world.enter("Igor", computer, "bird");
        REQUIRE(isPassed(again));
        CHECK(again.getCharacterId() == 10);
        CHECK(isRefused(world.enter("Igor", phone, "cat"), DisconnectReason::WrongPassword));
    }
}

TEST_CASE("The locks open one after another") {
    World world;
    world.setRule(WorldRule::ServerPassword);
    world.setRule(WorldRule::PlayerPasswords);
    // Good at once for those who enter
    world.access.passwords.set(HostPassword::Server, "same");
    world.access.passwords.set(HostPassword::Operator, "same");
    world.access.operators.add("Igor");
    Device phone(world.folder, 10);

    EntryCheck check = world.enter("Igor", phone.clientId);
    CHECK(check.getQuestion().lock == PasswordLock::Server);
    phone.open(check, "same");
    REQUIRE(isPassed(check));
    CHECK(phone.windows == 2);
    // The password of an operator waits for the game
    CHECK_FALSE(world.isOperator(check));
    CHECK(isRefused(world.enter("Igor", 30, false), DisconnectReason::OldClient));

    const EntryCheck guest = world.enter("Anya", phone, "same");
    REQUIRE(isPassed(guest));
    CHECK_FALSE(world.isOperator(guest));
    CHECK(phone.windows == 1);
    CHECK(isRefused(world.enter("Steve", 30, false), DisconnectReason::OldClient));

    world.access.passwords.set(HostPassword::Server, "new");
    CHECK(isPassed(world.enter("Anya", phone, "new")));
    CHECK(phone.windows == 1);
}

TEST_CASE("An operator gives the password in the game") {
    World world;
    world.setPassword(HostPassword::Operator, "secret");
    world.access.operators.add("Igor");
    Device phone(world.folder, 10);
    EntryCheck check(world.access, {"Igor", 10, true});
    phone.open(check, "secret");
    CHECK(world.isOperator(check));
    CHECK(phone.windows == 1);
    CHECK_FALSE(world.isOperator(EntryCheck(world.access, {"Igor", 10, false})));
    CHECK_FALSE(world.isOperator(EntryCheck(world.access, {"Anya", 10, true})));
}

TEST_CASE("A new password of operators takes the rights from everyone who gave the old one") {
    World world;
    world.setPassword(HostPassword::Operator, "secret");
    world.access.operators.add("Igor");
    Device phone(world.folder, 10);
    EntryCheck check(world.access, {"Igor", 10, true});
    phone.open(check, "secret");
    REQUIRE(world.isOperator(check));

    // Neither the lists nor the same password change anything
    world.access.operators.add("Anya");
    world.access.bans.add("Griefer");
    world.setPassword(HostPassword::Server, "door");
    world.setPassword(HostPassword::Operator, "secret");
    CHECK(world.isOperator(check));

    world.setPassword(HostPassword::Operator, "new");
    CHECK_FALSE(world.isOperator(check));
    EntryCheck next(world.access, {"Igor", 10, true});
    phone.open(next, "new");
    CHECK(phone.windows == 1);
    CHECK(world.isOperator(next));

    // Without a password nobody is an operator, and an old one is a new one when it comes back
    world.setPassword(HostPassword::Operator, "");
    CHECK_FALSE(world.isOperator(next));
    world.setPassword(HostPassword::Operator, "new");
    CHECK_FALSE(world.isOperator(next));
}

TEST_CASE("An operator puts the password off and gives it later") {
    World world;
    world.setPassword(HostPassword::Operator, "secret");
    world.access.operators.add("Igor");
    Device phone(world.folder, 10);
    PasswordPrompt& prompt = phone.prompt;

    EntryCheck check(world.access, {"Igor", 10, true});
    prompt.ask(check.getQuestion());
    REQUIRE(prompt.isOpen());
    prompt.cancel();
    CHECK_FALSE(prompt.isOpen());
    CHECK(prompt.isWaiting());
    phone.enter("secret");
    CHECK_FALSE(phone.answer);

    SUBCASE("the same question") {
        prompt.reopen();
        REQUIRE(prompt.isOpen());
        phone.enter("secret");
        CHECK_FALSE(prompt.isWaiting());
        REQUIRE(phone.answer);
        check.answer(*phone.answer);
        CHECK(world.isOperator(check));
        // Nothing is left to answer
        prompt.reopen();
        CHECK_FALSE(prompt.isOpen());
    }
    SUBCASE("a wrong password opens the window again") {
        prompt.reopen();
        phone.enter("guess");
        check.answer(*phone.answer);
        prompt.ask(check.getQuestion());
        CHECK(prompt.isOpen());
        CHECK(prompt.getWrongPassword() == "guess");
    }
    SUBCASE("the password was changed") {
        CHECK_FALSE(check.isOutdated());
        world.setPassword(HostPassword::Operator, "new");
        CHECK(check.isOutdated());
        EntryCheck next(world.access, {"Igor", 10, true});
        prompt.ask(next.getQuestion());
        REQUIRE(prompt.isOpen());
        phone.enter("new");
        next.answer(*phone.answer);
        CHECK(world.isOperator(next));
    }
    SUBCASE("the host has changed his mind") {
        prompt.withdraw();
        CHECK_FALSE(prompt.isWaiting());
        prompt.reopen();
        CHECK_FALSE(prompt.isOpen());
        // And once more
        prompt.ask(EntryCheck(world.access, {"Igor", 10, true}).getQuestion());
        CHECK(prompt.isOpen());
    }
}

TEST_CASE("The host may not need the key that a device is still making") {
    World world;
    world.setPassword(HostPassword::Operator, "secret");
    world.access.operators.add("Igor");
    Device phone(world.folder, 10);
    PasswordPrompt& prompt = phone.prompt;
    EntryCheck check(world.access, {"Igor", 10, true});
    prompt.ask(check.getQuestion());
    prompt.enter("secret");
    REQUIRE(prompt.isCounting());

    SUBCASE("there is a new password") {
        world.setPassword(HostPassword::Operator, "new");
        prompt.ask(EntryCheck(world.access, {"Igor", 10, true}).getQuestion());
        CHECK(prompt.isOpen());
    }
    SUBCASE("this guest is not an operator any more") {
        prompt.withdraw();
    }
    CHECK_FALSE(prompt.isCounting());
    prompt.tick();
    CHECK_FALSE(phone.answer);
}

TEST_CASE("An answer is good for one question") {
    World world;
    world.setRule(WorldRule::ServerPassword);
    world.setPassword(HostPassword::Server, "door");
    EntryCheck check = world.enter("Igor", 10);
    const PasswordQuestion old = check.getQuestion();
    const PasswordMark::Key key = PasswordMark::makeKey("door", old.salt, old.iterations);
    PasswordAnswer other = PasswordAnswer::make(old, key);
    other.lock = PasswordLock::Operator;
    check.answer(other);
    CHECK(check.getState() == EntryCheck::State::Asking);

    // Overheard, then sent by somebody else
    EntryCheck stranger = world.enter("Igor", 11);
    stranger.answer(PasswordAnswer::make(old, key));
    CHECK(stranger.getState() == EntryCheck::State::Asking);
    CHECK(stranger.getQuestion().isRepeated);

    // The host has removed the password in the meantime
    world.access.passwords.set(HostPassword::Server, "");
    check.answer(PasswordAnswer::make(old, key));
    CHECK(isPassed(check));
}
