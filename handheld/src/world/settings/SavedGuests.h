#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "../../nbt/Tag.h"
#include "../../server/access/WorldAccess.h"
#include "../level/storage/PlayerStorage.h"
#include "WorldPlayers.h"

class Player;

// The guests whose characters a world keeps, for the pages: of a closed world, and of the one that is being played while
// they are away. Every change is saved at once
class SavedGuests
{
public:
    /// @param worldFolder Empty for a world without files: it has no saved guests
    /// @param playing These are left out
    SavedGuests(const std::string& worldFolder, WorldAccess& access, const std::vector<Player*>* playing = nullptr);

    /// By the names. The files are read at the first call
    std::vector<WorldPlayer> getPlayers() const;
    /// The game has saved this character
    void refresh(int characterId);
    /// Takes the files that were added or deleted since the last look
    /// @return False when there are none
    bool reload();

    /// These do not ask about the rights
    void act(PlayerAction action, int id);
    void setGameType(int id, int gameType);

private:
    struct Guest {
        // Goes to operators instead of the character: its number is the one of a device
        int id = 0;
        int characterId = 0;
        std::string savedName;
        int ownGameType = GameType::Undefined;
    };

    void load() const;
    std::optional<Guest> read(int characterId) const;
    Guest* find(int id);
    std::string getName(const Guest& guest) const;
    bool isPlaying(int characterId) const;
    // Without passwords two devices can have the same name
    bool isNameShared(const Guest& guest) const;
    void remove(const Guest& guest);
    void changeTags(const Guest& guest, const std::function<void(CompoundTag&)>& change);

    WorldAccess& access;
    const std::vector<Player*>* playing;
    const bool hasFiles;
    PlayerStorage storage;
    mutable bool isLoaded = false;
    mutable std::vector<Guest> guests;
    mutable std::vector<int> savedIds; // of the last look, with the damaged files
    mutable int lastId = 0;
};
