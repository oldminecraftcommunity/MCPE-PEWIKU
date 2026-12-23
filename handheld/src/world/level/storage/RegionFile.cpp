#include "RegionFile.h"
#include "../../../platform/log.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <climits>

const int SECTOR_BYTES = 4096;
const int SECTOR_INTS = SECTOR_BYTES / 4;
const int SECTOR_COLS = 32;
// Places in the file are ints
const int MAX_SECTORS = INT_MAX / SECTOR_BYTES;

static const char* const REGION_DAT_NAME = "chunks.dat";

static void logAssert(size_t actual, size_t expected) {
    if (actual != expected) {
        LOGI("ERROR: I/O operation failed ({} vs {})\n", actual, expected);
    }
}

RegionFile::RegionFile(const std::string& basePath) : file(nullptr), offsets(SECTOR_INTS) {
    filename = basePath;
    filename += "/";
    filename += REGION_DAT_NAME;
}

RegionFile::~RegionFile() {
    close();
}

bool RegionFile::open() {
    close();
    std::ranges::fill(offsets, 0);

    // attempt to open file
    file = fopen(filename.c_str(), "r+b");
    if (file) {
        // read offset table
        logAssert(fread(offsets.data(), sizeof(int), SECTOR_INTS, file), SECTOR_INTS);
        for (int& offset : offsets) {
            const int base = offset >> 8, count = offset & 0xff;
            // not written or damaged
            if (base < 1 || base + count > MAX_SECTORS) offset = 0;
        }
        return true;
    }

    // new world, and not a file that is only in use by another program
    if (errno == ENOENT) file = fopen(filename.c_str(), "w+b");
    if (!file) {
        LOGE("Can't open {}\n", filename);
        return false;
    }

    // write sector header (all zeroes)
    logAssert(fwrite(offsets.data(), sizeof(int), SECTOR_INTS, file), SECTOR_INTS);
    return true;
}

void RegionFile::close() {
    if (file) {
        fclose(file);
        file = nullptr;
    }
}

std::vector<unsigned char> RegionFile::readChunk(int x, int z, int minSize) {
    int& offset = offsets[x + z * SECTOR_COLS];
    // not written to file yet
    if (offset == 0) return {};

    // The size counts itself
    int size = 0;
    const int headSize = sizeof(size);
    const int maxSize = (offset & 0xff) * SECTOR_BYTES;
    std::vector<unsigned char> chunkData;
    fseek(file, (offset >> 8) * SECTOR_BYTES, SEEK_SET);
    if (fread(&size, headSize, 1, file) == 1 && size >= headSize + minSize && size <= maxSize) {
        chunkData.resize(size - headSize);
        if (fread(chunkData.data(), 1, chunkData.size(), file) != chunkData.size()) chunkData.clear();
    }
    // The place of a damaged chunk can belong to another one
    if (chunkData.empty()) offset = 0;
    return chunkData;
}

bool RegionFile::writeChunk(int x, int z, RakNet::BitStream& chunkData) {
    int size = chunkData.GetNumberOfBytesUsed() + sizeof(int);
    int sectorsNeeded = (size / SECTOR_BYTES) + 1;

    if (sectorsNeeded > 255) {
        LOGI("ERROR: Chunk is too big to be saved to file\n");
        return false;
    }

    int& offset = offsets[x + z * SECTOR_COLS];
    if ((offset & 0xff) == sectorsNeeded) {
        // the sector can be written on top of its old data
        write(offset >> 8, chunkData);
    } else {
        // we need a new location, the old one is free now
        offset = 0;
        const int slot = findFreeSectors(sectorsNeeded);
        offset = (slot << 8) | sectorsNeeded;
        write(slot, chunkData);

        // write sector data
        fseek(file, (x + z * SECTOR_COLS) * sizeof(int), SEEK_SET);
        fwrite(&offset, sizeof(int), 1, file);
    }

    return true;
}

// The first sectors in a row that belong to no chunk
int RegionFile::findFreeSectors(int count) const {
    std::vector<bool> isTaken(MAX_SECTORS);
    isTaken[0] = true; // the table
    for (int offset : offsets)
        std::fill_n(isTaken.begin() + (offset >> 8), offset & 0xff, true);
    return static_cast<int>(std::search_n(isTaken.begin(), isTaken.end(), count, false) - isTaken.begin());
}

bool RegionFile::write(int sector, RakNet::BitStream& chunkData) {
    fseek(file, sector * SECTOR_BYTES, SEEK_SET);
    //LOGI("writing {} B to sector {}\n", chunkData.GetNumberOfBytesUsed(), sector);
    int size = chunkData.GetNumberOfBytesUsed() + sizeof(int);
    logAssert(fwrite(&size, sizeof(int), 1, file), 1);
    logAssert(fwrite(chunkData.GetData(), 1, chunkData.GetNumberOfBytesUsed(), file), chunkData.GetNumberOfBytesUsed());

    // The file consists of whole sectors
    static constexpr std::array<char, SECTOR_BYTES> zeros{};
    const size_t rest = SECTOR_BYTES - size % SECTOR_BYTES;
    logAssert(fwrite(zeros.data(), 1, rest, file), rest);

    return true;
}
