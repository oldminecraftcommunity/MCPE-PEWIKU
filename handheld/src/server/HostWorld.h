#pragma once

#include <string>

#include "../world/settings/LevelDataSettings.h"

class Level;
class WorldHost;

// The world that this game or a dedicated server runs, for its own pages. A new mode comes with the next start
class HostWorld : public LevelDataSettings
{
public:
    HostWorld(Level& level, WorldHost& host);

    void setDifficulty(int difficulty) override;
    void say(const std::string& text) override;

protected:
    LevelData& getData() override;
    void applyRule(WorldRule rule, bool isOn) override;
    void changed() override;

private:
    Level& level;
    WorldHost& host;
};
