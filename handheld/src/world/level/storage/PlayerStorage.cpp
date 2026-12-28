#include "PlayerStorage.h"

#include <algorithm>
#include <charconv>
#include <filesystem>
#include <string_view>

#include "FolderMethods.h"
#include "SaveFile.h"
#include "../../entity/player/Player.h"
#include "../../../nbt/NbtIo.h"

constexpr std::string_view Signature("PLR\0", 4);
constexpr int Version = 1;

static bool isWhole(const SaveFile::Content& file) {
    return file.isComplete && file.version == Version && NbtIo::isWhole(file.data);
}

PlayerStorage::PlayerStorage(const std::string& levelPath) : folder(levelPath + "/players") {}

SaveFile PlayerStorage::getFile(int characterId) const {
    return SaveFile(folder + "/" + std::to_string(characterId) + ".dat", Signature, isWhole);
}

void PlayerStorage::save(Player& player) const {
    if (player.characterId == 0) return;

    CompoundTag tag;
    player.saveWithoutId(tag);
    // A guest that comes back is not in the bed
    tag.putBoolean("Sleeping", false);
    write(player.characterId, tag);
}

bool PlayerStorage::load(Player& player) const {
    const std::optional<CompoundTag> tag = read(player.characterId);
    if (!tag) return false;
    player.load(*tag);
    return true;
}

std::vector<int> PlayerStorage::getIds() const {
    std::vector<int> ids;
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(folder, error)) {
        const std::string name = entry.path().filename().string();
        int id = 0;
        const auto [end, problem] = std::from_chars(name.data(), name.data() + name.size(), id);
        // The backup can be all that is left
        const std::string_view rest(end, name.data() + name.size() - end);
        if (problem != std::errc() || (rest != ".dat" && rest != ".dat_old")) continue;
        if (std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

std::optional<CompoundTag> PlayerStorage::read(int characterId) const {
    if (characterId == 0) return std::nullopt;
    const SaveFile::Content file = getFile(characterId).read();
    return isWhole(file) ? NbtIo::read(file.data) : std::nullopt;
}

void PlayerStorage::write(int characterId, const CompoundTag& tag) const {
    if (createFolderIfNotExists(folder.c_str())) getFile(characterId).save(Version, NbtIo::write(tag));
}

void PlayerStorage::remove(int characterId) const {
    getFile(characterId).remove();
}
