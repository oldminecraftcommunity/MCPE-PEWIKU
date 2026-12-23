#include <doctest/doctest.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <iterator>
#include <string>
#include <vector>

#include <raknet/BitStream.h>

#include "world/level/storage/RegionFile.h"

namespace {

const char* const Folder = "./region-file-test";
constexpr int SectorSize = 4096;
// A chunk of the game, 21 sectors with its size
constexpr int ChunkSize = 82176;
constexpr int ChunkSectors = 21;
// Without light, 13 sectors
constexpr int SmallSize = 49408;
constexpr int Lost = -1;

using Values = std::vector<int>;

std::string pathOfFile() {
    return std::string(Folder) + "/chunks.dat";
}

// Every byte of a chunk has the same value
void write(RegionFile& file, int x, int value, int size = ChunkSize) {
    std::vector<unsigned char> bytes(size, static_cast<unsigned char>(value));
    RakNet::BitStream stream(bytes.data(), size, false);
    REQUIRE(file.writeChunk(x, 0, stream));
}

void write(const Values& values, int size = ChunkSize) {
    RegionFile file(Folder);
    REQUIRE(file.open());
    for (int x = 0; x < static_cast<int>(values.size()); ++x)
        write(file, x, values[x], size);
}

Values read(RegionFile& file) {
    Values values;
    for (int x = 0; x < 3; ++x) {
        const std::vector<unsigned char> bytes = file.readChunk(x, 0, SmallSize);
        const bool isWhole = std::count(bytes.begin(), bytes.end(), bytes.empty() ? 0 : bytes[0]) == std::ssize(bytes);
        CHECK(isWhole);
        values.push_back(bytes.empty() ? Lost : bytes[0]);
    }
    return values;
}

Values read() {
    RegionFile file(Folder);
    REQUIRE(file.open());
    return read(file);
}

// The chunks 1, 2, 3 of the usual size start at the sectors 1, 22 and 43
void makeFile(int size = ChunkSize) {
    std::filesystem::remove_all(Folder);
    std::filesystem::create_directory(Folder);
    write({1, 2, 3}, size);
}

void putInt(long place, int value) {
    std::FILE* file = std::fopen(pathOfFile().c_str(), "r+b");
    REQUIRE(file);
    std::fseek(file, place, SEEK_SET);
    std::fwrite(&value, sizeof(value), 1, file);
    std::fclose(file);
}

} // namespace

TEST_CASE("Chunks are read as they were written") {
    makeFile();
    CHECK(read() == Values{1, 2, 3});
    CHECK(std::filesystem::file_size(pathOfFile()) == (1 + 3 * ChunkSectors) * SectorSize);
    write({4, 5});
    CHECK(read() == Values{4, 5, 3});
    std::filesystem::remove_all(Folder);
}

TEST_CASE("A cut file loses only the chunks behind the cut") {
    constexpr int Second = (1 + ChunkSectors) * SectorSize, Third = Second + ChunkSectors * SectorSize;
    struct Cut {
        std::string place;
        int size;
        Values left;
    };
    for (const Cut& cut : {
             Cut{"an empty file", 0, {Lost, Lost, Lost}},
             Cut{"in the table", 6, {Lost, Lost, Lost}},
             Cut{"behind the table", SectorSize, {Lost, Lost, Lost}},
             Cut{"in the size of a chunk", Second + 2, {1, Lost, Lost}},
             Cut{"in a chunk", Second + 1000, {1, Lost, Lost}},
             Cut{"before the last byte", Third + 4 + ChunkSize - 1, {1, 2, Lost}},
         }) {
        CAPTURE(cut.place);
        makeFile();
        std::filesystem::resize_file(pathOfFile(), cut.size);
        CHECK(read() == cut.left);

        write({4, 5, 6});
        CHECK(read() == Values{4, 5, 6});
    }
    std::filesystem::remove_all(Folder);
}

TEST_CASE("A damaged chunk is not read and can be written again") {
    constexpr int Size = (1 + ChunkSectors) * SectorSize, TableEntry = 4;
    struct Damage {
        std::string what;
        int place, value;
    };
    for (const Damage& damage : {
             Damage{"no size", Size, 0},
             Damage{"a negative size", Size, -1},
             Damage{"a size below the smallest", Size, 4 + SmallSize - 1},
             Damage{"a size over its sectors", Size, ChunkSectors * SectorSize + 1},
             Damage{"blocks over the size", Size, 0x01010101},
             Damage{"a place before the file", TableEntry, -1},
             Damage{"the place of the table", TableEntry, ChunkSectors},
             Damage{"a place too far for an int", TableEntry, 0x7fffff00 + ChunkSectors},
             Damage{"a place behind the file", TableEntry, 1000 << 8 | ChunkSectors},
             Damage{"a place in other chunks", TableEntry, 30 << 8 | ChunkSectors},
             Damage{"many sectors in other chunks", TableEntry, 30 << 8 | 0xff},
             Damage{"too few sectors", TableEntry, (1 + ChunkSectors) << 8 | 1},
         }) {
        CAPTURE(damage.what);
        makeFile();
        putInt(damage.place, damage.value);
        {
            RegionFile file(Folder);
            REQUIRE(file.open());
            CHECK(read(file) == Values{1, Lost, 3});
            write(file, 1, 5);
        }
        CHECK(read() == Values{1, 5, 3});
        CHECK(std::filesystem::file_size(pathOfFile()) <= (1 + 4 * ChunkSectors) * SectorSize);
    }
    std::filesystem::remove_all(Folder);
}

TEST_CASE("A chunk that grows does not take the place of another one") {
    makeFile(SmallSize);
    Values values{1, 2, 3};
    for (int x : {0, 2, 1}) {
        CAPTURE(x);
        values[x] = x + 4;
        {
            RegionFile file(Folder);
            REQUIRE(file.open());
            write(file, x, values[x]);
        }
        CHECK(read() == values);
    }
    std::filesystem::remove_all(Folder);
}
