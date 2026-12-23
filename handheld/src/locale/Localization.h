#pragma once

#include <map>
#include <string>

// The strings of one language, read from the text of its .lang file
class Localization
{
public:
    Localization(const std::string& languageCode, const std::string& langFile);
    bool get(const std::string& key, std::string& out) const;

    std::string code, name, region;

private:
    std::map<std::string, std::string> strings;
};
