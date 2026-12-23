#include "Localization.h"
#include "../util/StringUtils.h"
#include <sstream>

Localization::Localization(const std::string& languageCode, const std::string& langFile) : code(languageCode) {
    std::istringstream input(langFile);
    if (Util::startsWith(langFile, "\xef\xbb\xbf")) input.ignore(3);
    for (std::string line; std::getline(input, line);) {
        const auto split = line.find('=');
        if (split == std::string::npos) continue;
        const std::string key = Util::stringTrim(line.substr(0, split));
        if (key.empty() || key[0] == '#') continue;
        strings[key] = Util::stringTrim(line.substr(split + 1));
    }
    get("language.name", name);
    get("language.region", region);
}

bool Localization::get(const std::string& key, std::string& out) const {
    const auto it = strings.find(key);
    if (it == strings.end()) return false;
    out = it->second;
    return true;
}
