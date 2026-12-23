#include <doctest/doctest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>

#include "Golden.h"
#include "world/level/storage/ExternalFileLevelStorage.h"
#include "world/level/storage/LevelData.h"

namespace {

const std::string Folder = "./level-dat-test";
const std::string LevelDat = Folder + "/level.dat", LevelDatOld = Folder + "/level.dat_old";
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

std::string fill(std::string bytes, std::size_t from, char value) {
    std::fill(bytes.begin() + from, bytes.end(), value);
    return bytes;
}

struct Damage {
    std::string what;
    std::string (*apply)(std::string bytes);
};

// The version and the size take 4 bytes each, the tags follow
const Damage Damages[] = {
    {"an empty file", [](std::string) { return std::string(); }},
    {"cut in the size", [](std::string bytes) { return bytes.substr(0, 6); }},
    {"cut in the tags", [](std::string bytes) { return bytes.substr(0, bytes.size() / 2); }},
    {"without the last byte", [](std::string bytes) { return bytes.substr(0, bytes.size() - 1); }},
    {"only zeros", [](std::string bytes) { return fill(bytes, 0, '\0'); }},
    {"zeros in the second half", [](std::string bytes) { return fill(bytes, bytes.size() / 2, '\0'); }},
    {"no tags", [](std::string bytes) { return fill(bytes, 8, '\xff'); }},
};

void damageLevelDat(const Damage& damage) {
    std::string bytes;
    REQUIRE(readFile(LevelDat, bytes));
    std::ofstream(LevelDat, std::ios::binary) << damage.apply(bytes);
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
        damageLevelDat(damage);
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
        damageLevelDat(damage);
        save(3);
        CHECK(seedOfWorld() == 3);
        std::filesystem::remove(LevelDat);
        CHECK(seedOfWorld() == 1);
    }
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
