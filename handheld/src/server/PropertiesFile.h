#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

struct Property {
    std::string name, value;
};
using Properties = std::vector<Property>;

// A text file with lines `name=value`. Lines that begin with # are comments
class PropertiesFile
{
public:
    explicit PropertiesFile(const std::string& path);

    const Properties& getAll() const { return properties; }
    bool has(const std::string& name) const;
    /// Empty when there is no such line
    std::string get(const std::string& name) const;

    /// @return False when the file is the same as it was
    bool reload();

    /// Adds a line to the end, the rest of the file stays as it was written
    bool append(const Property& property, const std::string& comment);
    /// Changes the line with this name, the rest of the file stays as it was written
    bool set(const Property& property);

private:
    static std::optional<Property> parse(std::string line);
    std::optional<std::filesystem::file_time_type> getTime() const;
    void read();

    const std::string path;
    Properties properties;
    bool isEmpty = true;
    std::optional<std::filesystem::file_time_type> time;
};
