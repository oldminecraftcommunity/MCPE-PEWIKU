#include "NewWorld.h"

#include "../Difficulty.h"

NewWorld::NewWorld() : data(LevelSettings(0, GameType::Survival, Difficulty::NORMAL), "") {}

LevelSettings NewWorld::getLevelSettings() const {
    return LevelSettings(LevelSettings::parseSeed(seed), data.getGameType(), data.getDifficulty(), data.getRules());
}

void NewWorld::savePasswords(const std::string& folder) {
    PasswordBook(folder).takeFrom(passwords);
}
