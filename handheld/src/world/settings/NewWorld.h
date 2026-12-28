#pragma once

#include "../../server/access/PasswordBook.h"
#include "../level/LevelSettings.h"
#include "../level/storage/LevelData.h"
#include "LevelDataSettings.h"

// The form of a world that is not created yet
class NewWorld : public LevelDataSettings
{
public:
    NewWorld();

    void setName(const std::string& name) { data.setLevelName(name); }

    // As the player wrote it, see LevelSettings::parseSeed
    std::string seed;
    /// For Minecraft::selectLevel
    LevelSettings getLevelSettings() const;

    bool canEditEntry() const override { return true; }
    bool hasPassword(HostPassword password) const override { return passwords.has(password); }
    void setPassword(HostPassword password, const std::string& text) override { passwords.set(password, text); }
    /// The passwords wait here for the folder of the world: Minecraft::selectLevel makes it, and
    /// Minecraft::hostMultiplayer reads them there
    void savePasswords(const std::string& folder);

protected:
    LevelData& getData() override { return data; }

private:
    LevelData data;
    PasswordBook passwords{""};
};
