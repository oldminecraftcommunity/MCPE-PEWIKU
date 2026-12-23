#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>

#include "Damage.h"
#include "world/level/storage/ExternalFileLevelStorage.h"
#include "world/level/storage/LevelData.h"

namespace {

const std::string Folder = "./level-dat-test";
const std::string LevelDat = Folder + "/level.dat", LevelDatOld = Folder + "/level.dat_old";
constexpr std::size_t TagsAt = 8;
constexpr long NoWorld = -1, NoSeed = 0;

void makeFolder() {
    std::filesystem::remove_all(Folder);
    std::filesystem::create_directory(Folder);
}

void save(long seed) {
    LevelData level(LevelSettings(seed, GameType::Survival), "world");
    ExternalFileLevelStorage::saveLevelData(Folder, level, nullptr);
}

long seedOfWorld() {
    LevelData level;
    return ExternalFileLevelStorage::readLevelData(Folder, level) ? level.getSeed() : NoWorld;
}

} // namespace

TEST_CASE("The backup is read instead of a missing or damaged level.dat") {
    makeFolder();
    CHECK(seedOfWorld() == NoWorld);
    for (const Damage& damage : Damages) {
        CAPTURE(damage.what);
        save(1);
        save(2);
        CHECK(seedOfWorld() == 2);
        damageFile(LevelDat, TagsAt, damage);
        CHECK(seedOfWorld() == 1);
    }
    std::filesystem::remove(LevelDat);
    CHECK(seedOfWorld() == 1);
    std::filesystem::remove_all(Folder);
}

TEST_CASE("A world whose level.dat and backup are damaged is still there") {
    makeFolder();
    save(1);
    save(2);
    for (const std::string& path : {LevelDat, LevelDatOld})
        std::filesystem::resize_file(path, 20);
    CHECK(seedOfWorld() == NoSeed);
    std::filesystem::remove(LevelDatOld);
    CHECK(seedOfWorld() == NoSeed);
    std::filesystem::remove_all(Folder);
}

TEST_CASE("A damaged level.dat does not become the backup") {
    makeFolder();
    for (const Damage& damage : Damages) {
        CAPTURE(damage.what);
        save(1);
        save(2);
        damageFile(LevelDat, TagsAt, damage);
        save(3);
        CHECK(seedOfWorld() == 3);
        std::filesystem::remove(LevelDat);
        CHECK(seedOfWorld() == 1);
    }
    std::filesystem::remove_all(Folder);
}

TEST_CASE("A level.dat of version 1 is read and becomes the backup") {
    makeFolder();
    LevelData level(LevelSettings(1, GameType::Survival), "world");
    RakNet::BitStream data;
    level.v1_write(data);
    const int header[] = {1, static_cast<int>(data.GetNumberOfBytesUsed())};
    std::ofstream(LevelDat, std::ios::binary)
        .write(reinterpret_cast<const char*>(header), sizeof(header))
        .write(reinterpret_cast<const char*>(data.GetData()), header[1]);
    CHECK(seedOfWorld() == 1);
    save(2);
    CHECK(seedOfWorld() == 2);
    std::filesystem::remove(LevelDat);
    CHECK(seedOfWorld() == 1);
    std::filesystem::remove_all(Folder);
}

#ifdef __linux__
TEST_CASE("A full disk leaves the saved level.dat and its backup") {
    makeFolder();
    save(1);
    save(2);
    // Writing to this device fails as on a full disk
    std::filesystem::create_symlink("/dev/full", Folder + "/level.dat_new");
    save(3);
    CHECK(seedOfWorld() == 2);
    std::filesystem::remove(LevelDat);
    CHECK(seedOfWorld() == 1);
    std::filesystem::remove_all(Folder);
}
#endif
