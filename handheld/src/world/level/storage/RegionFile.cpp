#include "RegionFile.h"
#include "../../../platform/log.h"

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

RegionFile::RegionFile(const std::string& basePath) : file(nullptr) {
    filename = basePath;
    filename += "/";
    filename += REGION_DAT_NAME;

    offsets = new int[SECTOR_INTS];

    emptyChunk = new int[SECTOR_INTS];
    memset(emptyChunk, 0, SECTOR_INTS * sizeof(int));
}

RegionFile::~RegionFile() {
    close();
    delete[] offsets;
    delete[] emptyChunk;
}

bool RegionFile::open() {
    close();

    memset(offsets, 0, SECTOR_INTS * sizeof(int));
    // mark initial sector as blocked
    sectorFree[0] = false;

    // attempt to open file
    file = fopen(filename.c_str(), "r+b");
    if (file) {
        // read offset table
        logAssert(fread(offsets, sizeof(int), SECTOR_INTS, file), SECTOR_INTS);

        // setup blocked sectors
        for (int chunk = 0; chunk < SECTOR_INTS; chunk++) {
            const int base = offsets[chunk] >> 8;
            const int count = offsets[chunk] & 0xff;
            if (base < 1 || base + count > MAX_SECTORS) {
                // not written or damaged
                offsets[chunk] = 0;
                continue;
            }
            for (int i = 0; i < count; i++)
                sectorFree[base + i] = false;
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
    logAssert(fwrite(offsets, sizeof(int), SECTOR_INTS, file), SECTOR_INTS);
    return true;
}

void RegionFile::close() {
    if (file) {
        fclose(file);
        file = nullptr;
    }
}

std::vector<unsigned char> RegionFile::readChunk(int x, int z, int minSize) {
    const int offset = offsets[x + z * SECTOR_COLS];
    // not written to file yet
    if (offset == 0) return {};

    // The size counts itself
    int size = 0;
    const int headSize = sizeof(size);
    const int maxSize = (offset & 0xff) * SECTOR_BYTES;
    fseek(file, (offset >> 8) * SECTOR_BYTES, SEEK_SET);
    if (fread(&size, headSize, 1, file) != 1 || size < headSize + minSize || size > maxSize) return {};

    std::vector<unsigned char> chunkData(size - headSize);
    if (fread(chunkData.data(), 1, chunkData.size(), file) != chunkData.size()) return {};
    return chunkData;
}

bool RegionFile::writeChunk(int x, int z, RakNet::BitStream& chunkData) {
    int size = chunkData.GetNumberOfBytesUsed() + sizeof(int);

    int offset = offsets[x + z * SECTOR_COLS];
    int sectorNum = offset >> 8;
    int sectorCount = offset & 0xff;
    int sectorsNeeded = (size / SECTOR_BYTES) + 1;

    if (sectorsNeeded > 256) {
        LOGI("ERROR: Chunk is too big to be saved to file\n");
        return false;
    }

    if (sectorNum != 0 && sectorCount == sectorsNeeded) {
        // the sector can be written on top of its old data
        write(sectorNum, chunkData);
    } else {
        // we need a new location

        // mark old sectors as free
        for (int i = 0; i < sectorCount; i++) {
            sectorFree[sectorNum + i] = true;
        }

        // find an available slot with enough run length
        int slot = 0;
        int runLength = 0;
        bool extendFile = false;
        while (runLength < sectorsNeeded) {
            if (sectorFree.find(slot + runLength) == sectorFree.end()) {
                extendFile = true;
                break;
            }
            if (sectorFree[slot + runLength] == true) {
                runLength++;
            } else {
                slot = slot + runLength + 1;
                runLength = 0;
            }
        }

        if (extendFile) {
            fseek(file, 0, SEEK_END);
            for (int i = 0; i < (sectorsNeeded - runLength); i++) {
                fwrite(emptyChunk, sizeof(int), SECTOR_INTS, file);
                sectorFree[slot + i] = true;
            }
        }
        offsets[x + z * SECTOR_COLS] = (slot << 8) | sectorsNeeded;
        // mark slots as taken
        for (int i = 0; i < sectorsNeeded; i++) {
            sectorFree[slot + i] = false;
        }

        // write!
        write(slot, chunkData);

        // write sector data
        fseek(file, (x + z * SECTOR_COLS) * sizeof(int), SEEK_SET);
        fwrite(&offsets[x + z * SECTOR_COLS], sizeof(int), 1, file);
    }

    return true;
}

bool RegionFile::write(int sector, RakNet::BitStream& chunkData) {
    fseek(file, sector * SECTOR_BYTES, SEEK_SET);
    //LOGI("writing {} B to sector {}\n", chunkData.GetNumberOfBytesUsed(), sector);
    int size = chunkData.GetNumberOfBytesUsed() + sizeof(int);
    logAssert(fwrite(&size, sizeof(int), 1, file), 1);
    logAssert(fwrite(chunkData.GetData(), 1, chunkData.GetNumberOfBytesUsed(), file), chunkData.GetNumberOfBytesUsed());

    return true;
}
