#include "ServerFiles.h"

#include <vector>

#include "../world/settings/WorldSettings.h"

ServerFiles::ServerFiles(PropertiesFile& settingsFile, GameRulesFile& rulesFile)
    : settingsFile(settingsFile), rulesFile(rulesFile) {
    inFile.read(settingsFile.getAll());
}

Properties ServerFiles::update(WorldSettings& world) {
    Properties rejected;
    if (gameType) takeSettings(world);
    if (settingsFile.reload()) rejected = applySettings(world);
    gameType = world.getGameType();
    difficulty = world.getDifficulty();

    if (rulesFile.reload()) {
        const Properties rules = rulesFile.applyRules(world);
        rejected.insert(rejected.end(), rules.begin(), rules.end());
        rulesFile.applyPasswords(world);
    } else {
        rulesFile.takeRules(world);
    }
    return rejected;
}

void ServerFiles::takeSettings(const WorldSettings& world) {
    ServerSettings changed = inFile;
    if (world.getGameType() != *gameType) changed.gameType = world.getGameType();
    if (world.getDifficulty() != difficulty) changed.difficulty = world.getDifficulty().value_or(changed.difficulty);

    const std::vector<ServerSettings::Setting> before = inFile.getAll(), after = changed.getAll();
    for (std::size_t i = 0; i < after.size(); ++i)
        if (after[i].property.value != before[i].property.value) settingsFile.set(after[i].property);
    inFile = changed;
}

Properties ServerFiles::applySettings(WorldSettings& world) {
    ServerSettings changed = inFile;
    const Properties rejected = changed.read(settingsFile.getAll());
    // The other settings wait for the next start
    if (changed.gameType != inFile.gameType) world.setGameType(changed.gameType);
    if (changed.difficulty != inFile.difficulty) world.setDifficulty(changed.difficulty);
    inFile = changed;
    return rejected;
}
