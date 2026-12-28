#include "EntryCheck.h"

#include <random>

#include "../../network/ChatText.h"
#include "../../util/StringUtils.h"
#include "../../world/level/rules/WorldRules.h"

EntryCheck::EntryCheck(
    WorldAccess& access, const WorldRules& rules, const std::string& hostName, const Visitor& visitor
)
    : access(access), visitor(visitor) {
    begin(rules, hostName);
}

EntryCheck::EntryCheck(WorldAccess& access, const Visitor& visitor)
    : access(access), visitor(visitor), locks({PasswordLock::Operator}) {
    if (visitor.canAnswer && access.isOperator(visitor.name))
        askNext();
    else
        refuse(DisconnectReason::OldClient);
}

void EntryCheck::begin(const WorldRules& rules, const std::string& hostName) {
    // The rules of entry do not depend on the mode of the world
    const bool areNicksLocked = rules.get(WorldRule::PlayerPasswords, GameType::Survival);
    const std::string nick = Util::foldCase(visitor.name);

    if (access.bans.has(visitor.name, visitor.clientId)) return refuse(DisconnectReason::Banned);
    if (nick.starts_with(ChatText::ServerName)) return refuse(DisconnectReason::NameTaken);
    if (areNicksLocked && nick == Util::foldCase(hostName)) return refuse(DisconnectReason::NameTaken);

    // The password that the host has just set is for everyone who comes after that
    access.passwords.finish();
    if (rules.get(WorldRule::ServerPassword, GameType::Survival) && access.passwords.has(HostPassword::Server))
        locks.push_back(PasswordLock::Server);
    if (areNicksLocked) {
        // A game without the window of a password enters only as someone who owns nothing here
        const bool isFree =
            !access.passwords.hasNick(visitor.name) && access.passwords.getNick(visitor.clientId).empty();
        if (visitor.canAnswer || !isFree) locks.push_back(PasswordLock::Nick);
    }

    // An operator answers in the game and can put it off, see HostWorld::checkAccess()
    const bool needsWindow = !locks.empty() || access.isOperator(visitor.name);
    if (needsWindow && !visitor.canAnswer) return refuse(DisconnectReason::OldClient);
    askNext();
}

void EntryCheck::refuse(DisconnectReason why) {
    state = State::Refused;
    reason = why;
}

const PasswordMark* EntryCheck::getMark(PasswordLock lock) const {
    switch (lock) {
    case PasswordLock::Server: return access.passwords.get(HostPassword::Server);
    case PasswordLock::Nick: return access.passwords.getNickMark(visitor.name);
    case PasswordLock::Operator: return access.passwords.get(HostPassword::Operator);
    }
    return nullptr;
}

void EntryCheck::askNext() {
    question = PasswordQuestion();
    // The host may remove a password while the guest is typing it
    while (!locks.empty() && locks.front() != PasswordLock::Nick && !getMark(locks.front()))
        locks.erase(locks.begin());
    if (locks.empty()) {
        state = State::Passed;
        return;
    }

    question.lock = locks.front();
    question.nonce = PasswordMark::makeNonce();
    if (const PasswordMark* mark = getMark(question.lock)) {
        question.salt = mark->salt;
        question.iterations = mark->iterations;
    } else {
        question.isNew = true;
        question.salt = PasswordMark::makeSalt();
        question.iterations = access.passwords.getIterations();
    }
}

bool EntryCheck::isOutdated() const {
    const PasswordMark* mark = getMark(question.lock);
    return question.isNew != (mark == nullptr) || (mark && mark->salt != question.salt);
}

void EntryCheck::answer(const PasswordAnswer& answer) {
    if (state != State::Asking || answer.lock != question.lock) return;
    // Somebody else can have taken the nick, too
    if (isOutdated()) return askNext();

    if (question.isNew) {
        access.passwords.setNick(
            visitor.name, PasswordMark(question.salt, question.iterations, answer.key), chooseCharacter()
        );
    } else if (!answer.fits(question, *getMark(question.lock))) {
        if (++wrongTries == MaxTries) return refuse(DisconnectReason::WrongPassword);
        askNext();
        question.isRepeated = true;
        return;
    }

    if (question.lock == PasswordLock::Nick) ownsNick = true;
    if (question.lock == PasswordLock::Operator) operatorSalt = question.salt;
    locks.erase(locks.begin());
    askNext();
}

int EntryCheck::chooseCharacter() const {
    // The nick had a password before
    if (const int characterId = access.passwords.getCharacterId(visitor.name)) return characterId;
    // What this device had without a password
    int characterId = visitor.clientId;
    std::random_device random;
    while (characterId == 0 || !access.passwords.getNick(characterId).empty())
        characterId = static_cast<int>(random());
    return characterId;
}

int EntryCheck::getCharacterId() const {
    return ownsNick ? access.passwords.getCharacterId(visitor.name) : visitor.clientId;
}
