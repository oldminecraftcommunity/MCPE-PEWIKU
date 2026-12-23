#ifndef NET_MINECRAFT_WORLD_LEVEL_STORAGE__RegionFile_H__
#define NET_MINECRAFT_WORLD_LEVEL_STORAGE__RegionFile_H__

#include <map>
#include <span>
#include <string>
#include <raknet/BitStream.h>

using FreeSectorMap = std::map<int, bool>;

class RegionFile
{
public:
    RegionFile(const std::string& basePath);
    virtual ~RegionFile();

    // Makes the file if there is none
    bool open();
    // Fills chunkData. False if the chunk is not in the file or damaged
    bool readChunk(int x, int z, std::span<unsigned char> chunkData);
    bool writeChunk(int x, int z, RakNet::BitStream& chunkData);

private:
    bool write(int sector, RakNet::BitStream& chunkData);
    void close();

    FILE* file;
    std::string filename;
    int* offsets;
    int* emptyChunk;
    FreeSectorMap sectorFree;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_STORAGE__RegionFile_H__*/
