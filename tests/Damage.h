#ifndef PEWIKU_TESTS_DAMAGE_H
#define PEWIKU_TESTS_DAMAGE_H

#include <cstddef>
#include <string>
#include <vector>

// What a crash or a full disk leaves of a saved file. Its tags follow the version and the size, 4 bytes each
struct Damage {
    std::string what;
    std::string (*apply)(std::string bytes, std::size_t tags);
};

extern const std::vector<Damage> Damages;

// `tags` is the place where they start
void damageFile(const std::string& path, std::size_t tags, const Damage& damage);

#endif
