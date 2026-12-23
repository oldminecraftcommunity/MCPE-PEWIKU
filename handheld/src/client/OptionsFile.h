#ifndef NET_MINECRAFT_CLIENT__OptionsFile_H__
#define NET_MINECRAFT_CLIENT__OptionsFile_H__

//package net.minecraft.client;
#include <string>
#include <vector>
using StringVector = std::vector<std::string>;
class OptionsFile
{
public:
    OptionsFile();
    void save(const StringVector& settings);
    StringVector getOptionStrings();
    void setSettingsFolderPath(const std::string& path);

private:
    std::string settingsPath;
};

#endif /* NET_MINECRAFT_CLIENT__OptionsFile_H__ */
