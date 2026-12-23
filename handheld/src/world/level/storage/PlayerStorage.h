#ifndef NET_MINECRAFT_WORLD_LEVEL_STORAGE__PlayerStorage_H__
#define NET_MINECRAFT_WORLD_LEVEL_STORAGE__PlayerStorage_H__

//package net.minecraft.world.level.storage;

#include <string>

class Player;
class SaveFile;

// The guests of a world: a file for each one in the folder "players", named by Player::clientId
class PlayerStorage
{
public:
    explicit PlayerStorage(const std::string& levelPath);

    // Guests without an id are not saved
    void save(Player& player) const;
    // False if neither the file of the player nor its backup is whole
    bool load(Player& player) const;

private:
    SaveFile getFile(const Player& player) const;

    const std::string folder;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_STORAGE__PlayerStorage_H__*/
