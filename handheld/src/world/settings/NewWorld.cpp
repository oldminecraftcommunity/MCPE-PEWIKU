#include "NewWorld.h"

#include "../../server/access/PasswordBook.h"
#include "../Difficulty.h"

NewWorld::NewWorld() : data(LevelSettings(0, GameType::Survival, Difficulty::NORMAL), "") {}

LevelSettings NewWorld::getLevelSettings() const {
    return LevelSettings(LevelSettings::parseSeed(seed), data.getGameType(), data.getDifficulty(), data.getRules());
}

bool NewWorld::hasPassword(HostPassword password) const {
    return !passwords[static_cast<std::size_t>(password)].empty();
}

void NewWorld::setPassword(HostPassword password, const std::string& text) {
    passwords[static_cast<std::size_t>(password)] = text;
}

void NewWorld::savePasswords(const std::string& folder) const {
    PasswordBook book(folder);
    for (const HostPassword password : {HostPassword::Server, HostPassword::Operator})
        book.set(password, passwords[static_cast<std::size_t>(password)]);
}
