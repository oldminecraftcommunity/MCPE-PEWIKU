#include "PlayerStorage.h"

#include <optional>
#include <string_view>

#include "FolderMethods.h"
#include "SaveFile.h"
#include "../../entity/player/Player.h"
#include "../../../nbt/NbtIo.h"

constexpr std::string_view Signature("PLR\0", 4);
constexpr int Version = 1;

PlayerStorage::PlayerStorage(const std::string& levelPath) : folder(levelPath + "/players") {}

std::string PlayerStorage::getFileName(const Player& player) const {
    return folder + "/" + std::to_string(player.clientId) + ".dat";
}

void PlayerStorage::save(Player& player) const {
    if (player.clientId == 0 || !createFolderIfNotExists(folder.c_str())) return;

    CompoundTag tag;
    player.saveWithoutId(tag);
    // A guest that comes back is not in the bed
    tag.putBoolean("Sleeping", false);
    SaveFile(getFileName(player), Signature).save(Version, NbtIo::write(tag));
}

bool PlayerStorage::load(Player& player) const {
    if (player.clientId == 0) return false;

    const SaveFile::Content file = SaveFile(getFileName(player), Signature).read();
    if (!file.isComplete || file.version != Version) return false;

    const std::optional<CompoundTag> tag = NbtIo::read(file.data);
    if (!tag) return false;
    player.load(*tag);
    return true;
}
