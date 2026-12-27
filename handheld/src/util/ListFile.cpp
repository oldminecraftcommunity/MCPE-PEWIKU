#include "ListFile.h"

#include <fstream>
#include <utility>

#include "../platform/log.h"
#include "StringUtils.h"

ListFile::ListFile(std::string path) : path(std::move(path)) {}

std::optional<std::filesystem::file_time_type> ListFile::getTime() const {
    std::error_code error;
    const std::filesystem::file_time_type changed = std::filesystem::last_write_time(path, error);
    return error ? std::nullopt : std::optional(changed);
}

std::optional<std::vector<std::string>> ListFile::readChanged() {
    if (path.empty() || getTime() == time) return std::nullopt;
    time = getTime();

    comments.clear();
    std::vector<std::string> entries;
    std::ifstream file(path);
    for (std::string line; std::getline(file, line);) {
        // Notepad may begin a file with the mark of UTF-8
        if (line.starts_with("\xef\xbb\xbf")) line.erase(0, 3);
        line = Util::stringTrim(line);
        if (!line.empty()) (line[0] == '#' ? comments : entries).push_back(line);
    }
    return entries;
}

void ListFile::write(const std::vector<std::string>& entries) {
    if (path.empty()) return;

    // A full disk must not leave half of the list
    const std::string newPath = path + "_new";
    std::ofstream file(newPath);
    for (const std::vector<std::string>* lines : {&std::as_const(comments), &entries})
        for (const std::string& line : *lines)
            file << line << '\n';
    file.close();

    std::error_code error;
    if (file) std::filesystem::rename(newPath, path, error);
    if (!file || error) LOGE("Could not write {}\n", path);
    time = getTime();
}
