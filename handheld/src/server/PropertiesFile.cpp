#include "PropertiesFile.h"
#include <algorithm>
#include <fstream>
#include "../util/StringUtils.h"

PropertiesFile::PropertiesFile(const std::string& path) : path(path), isEmpty(true) {
    std::ifstream file(path.c_str());
    for (std::string line; std::getline(file, line); isEmpty = false) {
        // Notepad may begin a file with the mark of UTF-8
        if (isEmpty && line.compare(0, 3, "\xef\xbb\xbf") == 0) line.erase(0, 3);

        line = Util::stringTrim(line);
        const size_t separator = line.find('=');
        if (separator == std::string::npos || line[0] == '#') continue;
        properties.push_back(
            {Util::stringTrim(line.substr(0, separator)), Util::stringTrim(line.substr(separator + 1))}
        );
    }
}

bool PropertiesFile::has(const std::string& name) const {
    return std::any_of(properties.begin(), properties.end(), [&](const Property& p) { return p.name == name; });
}

bool PropertiesFile::append(const Property& property, const std::string& comment) {
    std::ofstream file(path.c_str(), std::ios::app);
    if (!isEmpty) file << '\n';
    file << "# " << comment << '\n' << property.name << '=' << property.value << '\n';
    file.close();
    if (!file) return false;

    properties.push_back(property);
    isEmpty = false;
    return true;
}
