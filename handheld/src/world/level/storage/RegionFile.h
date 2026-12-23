#ifndef NET_MINECRAFT_WORLD_LEVEL_STORAGE__RegionFile_H__
#define NET_MINECRAFT_WORLD_LEVEL_STORAGE__RegionFile_H__

#include <map>
#include <string>
#include <vector>
#include <raknet/BitStream.h>

using FreeSectorMap = std::map<int, bool>;

class RegionFile
{
public:
    RegionFile(const std::string& basePath);
    virtual ~RegionFile();

    // Makes the file if there is none
    bool open();
    // The bytes of a chunk, none if it is not in the file or damaged
    std::vector<unsigned char> readChunk(int x, int z, int minSize);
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
