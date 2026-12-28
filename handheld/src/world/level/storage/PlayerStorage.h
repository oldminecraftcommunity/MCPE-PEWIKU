#ifndef NET_MINECRAFT_WORLD_LEVEL_STORAGE__PlayerStorage_H__
#define NET_MINECRAFT_WORLD_LEVEL_STORAGE__PlayerStorage_H__

//package net.minecraft.world.level.storage;

#include <optional>
#include <string>
#include <vector>

#include "../../../nbt/Tag.h"

class Player;
class SaveFile;

// The guests of a world: a file for each one in the folder "players", named by Player::characterId
class PlayerStorage
{
public:
    explicit PlayerStorage(const std::string& levelPath);

    // Guests without an id are not saved
    void save(Player& player) const;
    // False if neither the file of the player nor its backup is whole
    bool load(Player& player) const;

    // For a world that is not open
    std::vector<int> getIds() const;
    std::optional<CompoundTag> read(int characterId) const;
    void write(int characterId, const CompoundTag& tag) const;
    void remove(int characterId) const;

private:
    SaveFile getFile(int characterId) const;

    const std::string folder;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_STORAGE__PlayerStorage_H__*/
