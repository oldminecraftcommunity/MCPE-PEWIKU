#pragma once

#include <optional>
#include <string>

#include "WorldSettings.h"

class LevelData;

// The settings of a world whose LevelData is in this game
class LevelDataSettings : public WorldSettings
{
public:
    std::string getName() const override;
    int getGameType() const override;
    std::optional<int> getDifficulty() const override;
    WorldRules getRules() const override;

    bool canEdit() const override { return true; }
    void setGameType(int gameType) override;
    void setDifficulty(int difficulty) override;
    void setRule(WorldRule rule, bool isOn) override;
    void resetRules() override;
    void setNotices(NoticeTopic topic, NoticeLevel level) override;

protected:
    virtual LevelData& getData() = 0;
    const LevelData& getData() const { return const_cast<LevelDataSettings*>(this)->getData(); }
    virtual void applyRule(WorldRule rule, bool isOn);
    // After each change
    virtual void changed() {}
};
