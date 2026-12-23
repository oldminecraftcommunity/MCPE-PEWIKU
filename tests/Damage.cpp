#include "Damage.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <fstream>

#include "Golden.h"

static std::string fill(std::string bytes, std::size_t from, char value) {
    std::fill(bytes.begin() + from, bytes.end(), value);
    return bytes;
}

const std::vector<Damage> Damages = {
    {"an empty file", [](std::string, std::size_t) { return std::string(); }},
    {"cut in the size", [](std::string bytes, std::size_t tags) { return bytes.substr(0, tags - 2); }},
    {"cut in the tags", [](std::string bytes, std::size_t) { return bytes.substr(0, bytes.size() / 2); }},
    {"without the last byte", [](std::string bytes, std::size_t) { return bytes.substr(0, bytes.size() - 1); }},
    {"only zeros", [](std::string bytes, std::size_t) { return fill(bytes, 0, '\0'); }},
    {"zeros in the second half", [](std::string bytes, std::size_t) { return fill(bytes, bytes.size() / 2, '\0'); }},
    {"no tags", [](std::string bytes, std::size_t tags) { return fill(bytes, tags, '\xff'); }},
};

void damageFile(const std::string& path, std::size_t tags, const Damage& damage) {
    std::string bytes;
    REQUIRE(readFile(path, bytes));
    std::ofstream(path, std::ios::binary) << damage.apply(bytes, tags);
}
