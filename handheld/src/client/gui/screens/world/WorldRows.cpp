#include "WorldRows.h"
#include "../../style/Colors.h"
#include "../../../../locale/I18n.h"
#include "../../../../world/Difficulty.h"
#include "../../../../world/item/Item.h"
#include "../../../../world/level/tile/Tile.h"
#include <algorithm>

constexpr int Difficulties = Difficulty::NIGHTMARE + 1;

GameTypeStrip::GameTypeStrip(Font& font, WorldSettings& world, bool hasItems) : ChoiceStrip(font), world(world) {
    const auto getItem = [hasItems](const ItemInstance& item) { return hasItems ? item : ItemInstance(); };
    add({WorldText::getGameType(GameType::Survival), getItem(ItemInstance(Item::sword_iron))});
    add({WorldText::getGameType(GameType::Creative), getItem(ItemInstance(Tile::redBrick))});
    onChoose = [this](int index) { this->world.setGameType(index == 0 ? GameType::Survival : GameType::Creative); };
    tick(nullptr);
}

void GameTypeStrip::tick(Minecraft* minecraft) {
    if (gameType.update(world.getGameType())) choose(world.getGameType() == GameType::Creative ? 1 : 0);
    ChoiceStrip::tick(minecraft);
}

DifficultyRow::DifficultyRow(WorldSettings& world)
    : SliderRow(I18n::get("options.difficulty"), Difficulties), world(world) {
    describe = [](const SliderRow& row) { return WorldText::getDifficulty(row.getStep()); };
    onChange = [this] { this->world.setDifficulty(getStep()); };
    tick(nullptr);
}

void DifficultyRow::tick(Minecraft* minecraft) {
    const int value = world.getDifficulty().value_or(Difficulty::NORMAL);
    if (!held && difficulty.update(value)) setStep(value);
    SliderRow::tick(minecraft);
}

NoticeRow::NoticeRow(WorldSettings& world, const NoticeTopicInfo& info)
    : SliderRow(I18n::get(std::string("gamerule.") + info.key), (int)info.levels.size()), world(world), info(info) {
    describe = [&info](const SliderRow& row) { return WorldText::getNoticeLevel(info.levels[row.getStep()]); };
    onChange = [this] { this->world.setNotices(this->info.topic, this->info.levels[getStep()]); };
    tick(nullptr);
}

void NoticeRow::tick(Minecraft* minecraft) {
    const NoticeLevel value = world.getNotices(info.topic);
    if (!held && level.update(value)) setStep((int)(std::ranges::find(info.levels, value) - info.levels.begin()));
    SliderRow::tick(minecraft);
}

std::string WorldText::getGameType(int gameType) {
    return I18n::get(
        gameType == GameType::Creative ? "createWorldScreen.gameMode.creative" : "createWorldScreen.gameMode.survival"
    );
}

std::string WorldText::getDifficulty(int difficulty) {
    static const char* const ids[Difficulties] = {
        "options.difficulty.peaceful", "options.difficulty.easy", "options.difficulty.normal",
        "options.difficulty.hard", "options.difficulty.nightmare"
    };
    return difficulty >= 0 && difficulty < Difficulties ? I18n::get(ids[difficulty]) : "";
}

std::string WorldText::getNoticeLevel(NoticeLevel level) {
    return I18n::get(std::string("gamerules.notices.") + ChatNotices::getName(level));
}

std::string WorldText::getOwnGameType(int gameType) {
    if (gameType == GameType::Undefined) return I18n::get("players.value.world");
    return I18n::get(gameType == GameType::Creative ? "players.value.creative" : "players.value.survival");
}

std::string WorldText::describe(const WorldPlayer& player) {
    if (player.isBanned) return I18n::get("players.role.banned");
    if (player.role == PlayerRole::Host) return I18n::get("players.role.host");
    if (player.role == PlayerRole::Operator) return I18n::get("players.role.operator");
    const std::string gameType = getOwnGameType(player.ownGameType);
    if (player.isOldClient) return "0.8.1, " + gameType;
    return player.needsPassword ? I18n::get("players.role.needsPassword") : gameType;
}

std::string WorldText::getName(const WorldPlayer& player) {
    const std::string name = player.name.empty() ? "?" : player.name;
    return player.isSelf ? I18n::format("players.self", {name}) : name;
}

int WorldText::getNameColor(const WorldPlayer& player) {
    return player.isBanned ? Colors::Banned : Colors::White;
}

std::string WorldText::countPlayers(const WorldPlayers& players) {
    const std::string count = std::to_string(players.getPlayers().size());
    const int most = players.getMaxPlayers();
    return most > 0 ? I18n::format("gui.ofTotal", {count, std::to_string(most)}) : count;
}

std::string WorldText::describeRules(const WorldSettings& world) {
    const int changed = world.countChangedRules();
    return changed > 0 ? I18n::format("gamerules.changed", {std::to_string(changed)}) : "";
}
