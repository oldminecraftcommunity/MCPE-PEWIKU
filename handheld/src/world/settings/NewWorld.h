#pragma once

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

protected:
    LevelData& getData() override { return data; }

private:
    LevelData data;
};
