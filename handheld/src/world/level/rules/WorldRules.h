#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

#include "ChatNotices.h"

class CompoundTag;

// The numbers are the bits of WorldInfoPacket and the places in WorldRules::getAll()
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

enum class WorldRuleGroup { Players, Chat, Mobs, World, Entry };

struct WorldRuleInfo {
    WorldRule rule;
    WorldRuleGroup group;
    // In level.dat and gamerules.properties; "gamerule." and the key is the name of the rule in the languages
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
    /// Null when there is no rule with this key
    static const WorldRuleInfo* find(std::string_view key);
    static bool isUsuallyOn(WorldRule rule, int gameType);

    bool get(WorldRule rule, int gameType) const;
    void set(WorldRule rule, bool isOn, int gameType);
    bool isChanged(WorldRule rule, int gameType) const;
    /// How many rules of the game are changed. The rules of entry do not count
    int countChanged(int gameType) const;

    /// A bit for each rule
    std::uint32_t getBits(int gameType) const;
    void setBits(std::uint32_t bits, int gameType);

    const ChatNotices& getNotices() const { return notices; }
    void setNotices(const ChatNotices& newNotices) { notices = newNotices; }

    CompoundTag save() const;
    void load(const CompoundTag& tag);

private:
    static std::size_t getIndex(WorldRule rule) { return static_cast<std::size_t>(rule); }

    std::array<std::optional<bool>, Count> values;
    ChatNotices notices;
};
