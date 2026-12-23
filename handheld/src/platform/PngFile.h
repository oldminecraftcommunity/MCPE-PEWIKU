#pragma once

#include <string>
#include <vector>

// Pictures that the game writes itself. A broken file is only an error, not a crash.
namespace PngFile {
struct Picture {
    int width = 0, height = 0;
    std::vector<unsigned char> pixels; // RGB from the top
};

bool read(const std::string& path, Picture& picture);
bool write(const std::string& path, const Picture& picture);
} // namespace PngFile
