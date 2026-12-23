#include <doctest/doctest.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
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
constexpr int Lost = -1;

using Values = std::vector<int>;

std::string pathOfFile() {
    return std::string(Folder) + "/chunks.dat";
}

// Every byte of a chunk has the same value
void write(const Values& values) {
    RegionFile file(Folder);
    REQUIRE(file.open());
    for (int x = 0; x < static_cast<int>(values.size()); ++x) {
        std::vector<unsigned char> bytes(ChunkSize, static_cast<unsigned char>(values[x]));
        RakNet::BitStream stream(bytes.data(), ChunkSize, false);
        REQUIRE(file.writeChunk(x, 0, stream));
    }
}

Values read() {
    RegionFile file(Folder);
    REQUIRE(file.open());
    Values values;
    for (int x = 0; x < 3; ++x) {
        std::vector<unsigned char> bytes(ChunkSize);
        const bool isRead = file.readChunk(x, 0, bytes);
        if (isRead) CHECK(std::count(bytes.begin(), bytes.end(), bytes[0]) == ChunkSize);
        values.push_back(isRead ? bytes[0] : Lost);
    }
    return values;
}

// The chunks 1, 2, 3 start at the sectors 1, 22 and 43
void makeFile() {
    std::filesystem::remove_all(Folder);
    std::filesystem::create_directory(Folder);
    write({1, 2, 3});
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
        const char* place;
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
        const char* what;
        int place, value;
    };
    for (const Damage& damage : {
             Damage{"no size", Size, 0},
             Damage{"a negative size", Size, -1},
             Damage{"a size without the last byte", Size, 4 + ChunkSize - 1},
             Damage{"a size over its sectors", Size, ChunkSectors * SectorSize + 1},
             Damage{"blocks over the size", Size, 0x01010101},
             Damage{"a place before the file", TableEntry, -1},
             Damage{"the place of the table", TableEntry, ChunkSectors},
             Damage{"a place too far for an int", TableEntry, 0x7fffff00 + ChunkSectors},
             Damage{"a place behind the file", TableEntry, 1000 << 8 | ChunkSectors},
             Damage{"too few sectors", TableEntry, (1 + ChunkSectors) << 8 | 1},
         }) {
        CAPTURE(damage.what);
        makeFile();
        putInt(damage.place, damage.value);
        CHECK(read() == Values{1, Lost, 3});

        write({4, 5});
        CHECK(read() == Values{4, 5, 3});
    }
    std::filesystem::remove_all(Folder);
}
