#include "PropertiesFile.h"
#include <algorithm>
#include <fstream>
#include <utility>
#include "../util/StringUtils.h"

PropertiesFile::PropertiesFile(const std::string& path) : path(path) {
    read();
}

std::optional<Property> PropertiesFile::parse(std::string line) {
    // Notepad may begin a file with the mark of UTF-8
    if (line.starts_with("\xef\xbb\xbf")) line.erase(0, 3);

    line = Util::stringTrim(line);
    const size_t separator = line.find('=');
    if (separator == std::string::npos || line[0] == '#') return std::nullopt;
    return Property{Util::stringTrim(line.substr(0, separator)), Util::stringTrim(line.substr(separator + 1))};
}

std::optional<std::filesystem::file_time_type> PropertiesFile::getTime() const {
    std::error_code error;
    const std::filesystem::file_time_type changed = std::filesystem::last_write_time(path, error);
    return error ? std::nullopt : std::optional(changed);
}

void PropertiesFile::read() {
    time = getTime();
    properties.clear();
    isEmpty = true;
    std::ifstream file(path.c_str());
    for (std::string line; std::getline(file, line); isEmpty = false)
        if (std::optional<Property> property = parse(line)) properties.push_back(std::move(*property));
}

bool PropertiesFile::reload() {
    if (getTime() == time) return false;
    read();
    return true;
}

bool PropertiesFile::has(const std::string& name) const {
    return std::any_of(properties.begin(), properties.end(), [&](const Property& p) { return p.name == name; });
}

std::string PropertiesFile::get(const std::string& name) const {
    // The last of two equal lines is the one that counts, as everywhere
    const auto it =
        std::find_if(properties.rbegin(), properties.rend(), [&](const Property& p) { return p.name == name; });
    return it == properties.rend() ? "" : it->value;
}

bool PropertiesFile::append(const Property& property, const std::string& comment) {
    std::ofstream file(path.c_str(), std::ios::app);
    if (!isEmpty) file << '\n';
    file << "# " << comment << '\n' << property.name << '=' << property.value << '\n';
    file.close();
    if (!file) return false;

    properties.push_back(property);
    isEmpty = false;
    time = getTime();
    return true;
}

bool PropertiesFile::set(const Property& property) {
    std::vector<std::string> lines;
    bool isFound = false;
    std::ifstream old(path.c_str());
    for (std::string line; std::getline(old, line); lines.push_back(line)) {
        const std::optional<Property> read = parse(line);
        if (!read || read->name != property.name) continue;
        line = property.name + '=' + property.value;
        isFound = true;
    }
    old.close();
    if (!isFound) return false;

    // A full disk must not leave half of the file
    const std::string newPath = path + "_new";
    std::ofstream file(newPath.c_str());
    for (const std::string& line : lines)
        file << line << '\n';
    file.close();
    std::error_code error;
    if (file) std::filesystem::rename(newPath, path, error);
    if (!file || error) return false;
    read();
    return true;
}
