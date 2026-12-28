#pragma once

#include "../../components/ChoiceStrip.h"
#include "../../components/rows/SliderRow.h"
#include "../../../../world/settings/WorldPlayers.h"
#include "../../../../world/settings/WorldSettings.h"
#include <optional>
#include <string>

// Someone else can change the value of a control too. An operator sees its own change at once, although the host has not
// answered yet: the control follows only the changes.
template <class Value> class FollowedValue
{
public:
    /// @return True when the control has to show another value
    bool update(const Value& value) {
        if (last == value) return false;
        last = value;
        return true;
    }

private:
    std::optional<Value> last;
};

class GameTypeStrip : public ChoiceStrip
{
public:
    /// @param hasItems In the forms of a world
    GameTypeStrip(Font& font, WorldSettings& world, bool hasItems);
    void tick(Minecraft* minecraft) override;

private:
    WorldSettings& world;
    FollowedValue<int> gameType;
};

class DifficultyRow : public SliderRow
{
public:
    explicit DifficultyRow(WorldSettings& world);
    void tick(Minecraft* minecraft) override;

private:
    WorldSettings& world;
    FollowedValue<int> difficulty;
};

// Who reads in the chat what the host and the operators do
class NoticeRow : public SliderRow
{
public:
    NoticeRow(WorldSettings& world, const NoticeTopicInfo& info);
    void tick(Minecraft* minecraft) override;

private:
    WorldSettings& world;
    const NoticeTopicInfo& info;
    FollowedValue<NoticeLevel> level;
};

namespace WorldText {
std::string getGameType(int gameType);
std::string getDifficulty(int difficulty);
std::string getNoticeLevel(NoticeLevel level);
/// For a player: "as in the world", "creative"
std::string getOwnGameType(int gameType);
/// At the right of a player's name: its role or its game mode
std::string describe(const WorldPlayer& player);
std::string getName(const WorldPlayer& player);
int getNameColor(const WorldPlayer& player);
/// "3 of 5" while the world is being played
std::string countPlayers(const WorldPlayers& players);
/// "2 changed"
std::string describeRules(const WorldSettings& world);
} // namespace WorldText
