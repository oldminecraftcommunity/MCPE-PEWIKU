#include "GameRulesFile.h"

#include "../locale/I18n.h"
#include "../world/settings/WorldSettings.h"

namespace {

constexpr const char* On = "true";
constexpr const char* Off = "false";

const struct {
    HostPassword password;
    const char* name;
} Passwords[] = {
    {HostPassword::Server, "password.server"},
    {HostPassword::Operator, "password.operators"},
};

// "Chat: World changes - nobody, everyone (nobody, named)"
std::string describe(const NoticeTopicInfo& info) {
    std::string texts, names;
    for (const NoticeLevel level : info.levels) {
        const std::string name = ChatNotices::getName(level), separator = names.empty() ? "" : ", ";
        texts += separator + I18n::get("gamerules.notices." + name);
        names += separator + name;
    }
    const std::string title = I18n::get(std::string("gamerule.") + info.key);
    return I18n::get("gamerules.group.chat") + ": " + title + " - " + texts + " (" + names + ')';
}

// Nothing when the value does not fit
std::optional<NoticeLevel> getLevel(const NoticeTopicInfo& info, const std::string& value) {
    if (value.empty()) return info.usual;
    for (const NoticeLevel level : info.levels)
        if (value == ChatNotices::getName(level)) return level;
    return std::nullopt;
}

} // namespace

GameRulesFile::GameRulesFile(const std::string& path) : file(path) {}

bool GameRulesFile::addMissing(const WorldSettings& world) {
    for (const WorldRuleInfo& info : WorldRules::getAll()) {
        if (file.has(info.key)) continue;
        std::string value = world.getRule(info.rule) ? On : Off;
        // Anyone from the internet can come to a server and take the name of another player
        if (info.rule == WorldRule::PlayerPasswords) value = On;
        std::string values = std::string(Off) + ", " + On;
        if (info.rule == WorldRule::MobSpawning) {
            // Usually it follows the mode of the world
            if (!world.isRuleChanged(info.rule)) value.clear();
            values += ", " + I18n::get("server.setting.mobSpawning.empty");
        }
        const std::string comment = I18n::get(std::string("gamerule.") + info.key) + " (" + values + ')';
        if (!file.append({info.key, value}, comment)) return false;
    }
    for (const NoticeTopicInfo& info : ChatNotices::getAll()) {
        if (file.has(info.key)) continue;
        if (!file.append({info.key, ChatNotices::getName(world.getNotices(info.topic))}, describe(info))) return false;
    }
    for (const auto& [password, name] : Passwords)
        if (!file.has(name) && !file.append({name, ""}, I18n::get(std::string("server.setting.") + name))) return false;
    return true;
}

std::optional<bool> GameRulesFile::getValue(WorldRule rule, const WorldSettings& world) const {
    const std::string value = file.get(WorldRules::getInfo(rule).key);
    if (value.empty()) return WorldRules::isUsuallyOn(rule, world.getGameType());
    return value == On || value == Off ? std::optional(value == On) : std::nullopt;
}

Properties GameRulesFile::applyRules(WorldSettings& world) const {
    Properties rejected;
    // Before the rules: the players hear about those too
    for (const NoticeTopicInfo& info : ChatNotices::getAll()) {
        if (!file.has(info.key)) continue;
        const std::string value = file.get(info.key);
        const std::optional<NoticeLevel> level = getLevel(info, value);
        if (!level)
            rejected.push_back({info.key, value});
        else if (world.getNotices(info.topic) != *level)
            world.setNotices(info.topic, *level);
    }
    for (const Property& property : file.getAll()) {
        if (property.name == Passwords[0].name || property.name == Passwords[1].name) continue;
        if (ChatNotices::find(property.name)) continue;
        const WorldRuleInfo* info = WorldRules::find(property.name);
        const std::optional<bool> isOn = info ? getValue(info->rule, world) : std::nullopt;
        if (!isOn)
            rejected.push_back(property);
        else if (world.getRule(info->rule) != *isOn)
            world.setRule(info->rule, *isOn);
    }
    return rejected;
}

void GameRulesFile::applyPasswords(WorldSettings& world) const {
    for (const auto& [password, name] : Passwords)
        world.setPassword(password, file.get(name));
}

void GameRulesFile::takeRules(const WorldSettings& world) {
    for (const WorldRuleInfo& info : WorldRules::getAll()) {
        const std::optional<bool> isOn = getValue(info.rule, world);
        if (isOn && world.getRule(info.rule) != *isOn) file.set({info.key, *isOn ? Off : On});
    }
}
