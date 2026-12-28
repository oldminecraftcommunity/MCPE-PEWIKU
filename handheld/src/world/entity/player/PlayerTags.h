#pragma once

#include "../../level/LevelSettings.h"
#include "../../../nbt/Tag.h"

// The tags of a saved player that the pages of a closed world read and change
namespace PlayerTags {

constexpr const char* Name = "Name";
constexpr const char* OwnGameType = "PlayerGameType";
constexpr const char* Inventory = "Inventory";
constexpr const char* Armor = "Armor";

/// Undefined for a player who plays in the mode of the world
inline int getGameType(const CompoundTag& tag) {
    if (!tag.contains(OwnGameType, TagType::Int)) return GameType::Undefined;
    const int gameType = tag.getInt(OwnGameType);
    return gameType == LevelSettings::validateGameType(gameType) ? gameType : GameType::Undefined;
}

inline void setGameType(CompoundTag& tag, int gameType) {
    if (gameType == GameType::Undefined)
        tag.remove(OwnGameType);
    else
        tag.putInt(OwnGameType, gameType);
}

inline void clearInventory(CompoundTag& tag) {
    tag.put(Inventory, ListTag());
    tag.put(Armor, ListTag());
}

} // namespace PlayerTags
