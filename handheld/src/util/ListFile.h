#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

// A text file with an entry on each line. Lines that begin with # are comments
class ListFile
{
public:
    /// @param path Empty for a list that is only in memory
    explicit ListFile(std::string path);

    /// False for a list that is only in memory
    bool isKept() const { return !path.empty(); }

    /// Nothing when the file is the same as after the last call. It may be changed by hand while the game runs
    std::optional<std::vector<std::string>> readChanged();
    /// The comments go to the beginning
    void write(const std::vector<std::string>& entries);

private:
    // Nothing when there is no file
    std::optional<std::filesystem::file_time_type> getTime() const;

    std::string path;
    std::vector<std::string> comments;
    std::optional<std::filesystem::file_time_type> time;
};
