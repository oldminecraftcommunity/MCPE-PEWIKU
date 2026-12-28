#ifndef NET_MINECRAFT_WORLD_LEVEL_STORAGE__SaveFile_H__
#define NET_MINECRAFT_WORLD_LEVEL_STORAGE__SaveFile_H__

#include <span>
#include <string>
#include <string_view>
#include <vector>

// A small file of a world: a signature, a version, the size of the data and the data
class SaveFile
{
public:
    struct Content {
        int version = 0;
        // What is left of it if the file is cut
        std::vector<unsigned char> data;
        bool isComplete = false;
    };
    using Check = bool (*)(const Content&);

    // The previous file is kept as a backup if the check finds it whole
    SaveFile(std::string path, std::string_view signature, Check isWhole);

    // Reads the backup if the file is damaged or missing
    Content read() const;
    // If the new file cannot be written, the previous one stays
    void save(int version, std::span<const unsigned char> data) const;
    // The file or its backup
    bool exists() const;
    void remove() const;

private:
    Content readFrom(const std::string& name) const;
    bool writeTo(const std::string& name, int version, std::span<const unsigned char> data) const;

    std::string path, backupPath;
    std::string_view signature;
    Check isWhole;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_STORAGE__SaveFile_H__*/
