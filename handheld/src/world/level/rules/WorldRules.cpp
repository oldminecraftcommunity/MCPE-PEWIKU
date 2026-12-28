#include "WorldRules.h"

#include <algorithm>

#include "../LevelSettings.h"
#include "../../../nbt/Tag.h"

const std::array<WorldRuleInfo, WorldRules::Count>& WorldRules::getAll() {
    static constexpr std::array<WorldRuleInfo, Count> rules = {{
        {WorldRule::KeepInventory, WorldRuleGroup::Players, "keepInventory"},
        {WorldRule::NameTags, WorldRuleGroup::Players, "nameTags"},
        {WorldRule::PlayerCombat, WorldRuleGroup::Players, "pvp"},
        {WorldRule::FallDamage, WorldRuleGroup::Players, "fallDamage"},
        {WorldRule::DeathMessages, WorldRuleGroup::Players, "deathMessages"},
        {WorldRule::MobSpawning, WorldRuleGroup::Mobs, "mobSpawning"},
        {WorldRule::MobPickup, WorldRuleGroup::Mobs, "mobPickup"},
        {WorldRule::MobGriefing, WorldRuleGroup::Mobs, "mobGriefing"},
        {WorldRule::MobLoot, WorldRuleGroup::Mobs, "mobLoot"},
        {WorldRule::DayCycle, WorldRuleGroup::World, "dayCycle"},
        {WorldRule::FireSpread, WorldRuleGroup::World, "fireSpread"},
        {WorldRule::ServerPassword, WorldRuleGroup::Entry, "serverPassword"},
        {WorldRule::PlayerPasswords, WorldRuleGroup::Entry, "playerPasswords"},
    }};
    return rules;
}

const WorldRuleInfo* WorldRules::find(std::string_view key) {
    const auto& all = getAll();
    const auto it = std::find_if(all.begin(), all.end(), [&](const WorldRuleInfo& info) { return info.key == key; });
    return it == all.end() ? nullptr : &*it;
}

bool WorldRules::isUsuallyOn(WorldRule rule, int gameType) {
    switch (rule) {
    case WorldRule::MobSpawning: return gameType == GameType::Survival;
    case WorldRule::KeepInventory:
    case WorldRule::ServerPassword:
    case WorldRule::PlayerPasswords: return false;
    default: return true;
    }
}

bool WorldRules::get(WorldRule rule, int gameType) const {
    return values[getIndex(rule)].value_or(isUsuallyOn(rule, gameType));
}

void WorldRules::set(WorldRule rule, bool isOn, int gameType) {
    std::optional<bool>& value = values[getIndex(rule)];
    if (isOn == isUsuallyOn(rule, gameType))
        value.reset();
    else
        value = isOn;
}

bool WorldRules::isChanged(WorldRule rule, int gameType) const {
    return get(rule, gameType) != isUsuallyOn(rule, gameType);
}

int WorldRules::countChanged(int gameType) const {
    const auto& all = getAll();
    return static_cast<int>(std::count_if(all.begin(), all.end(), [&](const WorldRuleInfo& info) {
        return info.group != WorldRuleGroup::Entry && isChanged(info.rule, gameType);
    }));
}

std::uint32_t WorldRules::getBits(int gameType) const {
    std::uint32_t bits = 0;
    for (const WorldRuleInfo& info : getAll())
        if (get(info.rule, gameType)) bits |= 1u << getIndex(info.rule);
    return bits;
}

void WorldRules::setBits(std::uint32_t bits, int gameType) {
    for (const WorldRuleInfo& info : getAll())
        set(info.rule, (bits >> getIndex(info.rule) & 1) != 0, gameType);
}

CompoundTag WorldRules::save() const {
    CompoundTag tag;
    for (const WorldRuleInfo& info : getAll())
        if (const std::optional<bool>& value = values[getIndex(info.rule)]) tag.putBoolean(info.key, *value);
    notices.save(tag);
    return tag;
}

void WorldRules::load(const CompoundTag& tag) {
    for (const WorldRuleInfo& info : getAll()) {
        std::optional<bool>& value = values[getIndex(info.rule)];
        value.reset();
        if (tag.contains(info.key, TagType::Byte)) value = tag.getBoolean(info.key);
    }
    notices.load(tag);
}
