#ifndef NET_MINECRAFT_WORLD_LEVEL_STORAGE__RegionFile_H__
#define NET_MINECRAFT_WORLD_LEVEL_STORAGE__RegionFile_H__

#include <string>
#include <vector>
#include <raknet/BitStream.h>

class RegionFile
{
public:
    RegionFile(const std::string& basePath);
    virtual ~RegionFile();

    // Makes the file if there is none
    bool open();
    // The bytes of a chunk. None if it is not in the file or damaged, then it also loses its place
    std::vector<unsigned char> readChunk(int x, int z, int minSize);
    bool writeChunk(int x, int z, RakNet::BitStream& chunkData);

private:
    int findFreeSectors(int count) const;
    bool write(int sector, RakNet::BitStream& chunkData);
    void close();

    FILE* file;
    std::string filename;
    std::vector<int> offsets;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_STORAGE__RegionFile_H__*/
