#pragma once

#include <array>
#include <optional>

class CompoundTag;

// The numbers are the places in WorldRules::getAll()
enum class WorldRule {
    KeepInventory,
    NameTags,
    PlayerCombat,
    FallDamage,
    DeathMessages,
    MobSpawning,
    MobPickup,
    MobGriefing,
    MobLoot,
    DayCycle,
    FireSpread,
    ServerPassword,
    PlayerPasswords,
};

enum class WorldRuleGroup { Players, Mobs, World, Entry };

struct WorldRuleInfo {
    WorldRule rule;
    WorldRuleGroup group;
    // In level.dat; "gamerule." and the key is the name of the rule in the languages
    const char* key;
};

// What is allowed in a world. Only values that differ from the usual ones are kept, so the rest follows
// the game type of the world
class WorldRules
{
public:
    static constexpr int Count = 13;
    /// All rules in the order of the pages
    static const std::array<WorldRuleInfo, Count>& getAll();
    static const WorldRuleInfo& getInfo(WorldRule rule) { return getAll()[getIndex(rule)]; }
    static bool isUsuallyOn(WorldRule rule, int gameType);

    bool get(WorldRule rule, int gameType) const;
    void set(WorldRule rule, bool isOn, int gameType);
    bool isChanged(WorldRule rule, int gameType) const;
    /// How many rules of the game are changed. The rules of entry do not count
    int countChanged(int gameType) const;

    CompoundTag save() const;
    void load(const CompoundTag& tag);

private:
    static std::size_t getIndex(WorldRule rule) { return static_cast<std::size_t>(rule); }

    std::array<std::optional<bool>, Count> values;
};
