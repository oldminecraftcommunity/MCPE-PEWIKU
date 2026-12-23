#ifndef PEWIKU_TESTS_HASH_H
#define PEWIKU_TESTS_HASH_H

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>

// FNV-1a, 64 bit.
class Hash
{
public:
    void add(const void* data, std::size_t size) {
        const unsigned char* bytes = static_cast<const unsigned char*>(data);
        for (std::size_t i = 0; i < size; ++i) {
            value_ ^= bytes[i];
            value_ *= 1099511628211ull;
        }
    }

    std::string hex() const {
        char text[17];
        std::snprintf(text, sizeof(text), "%016llx", static_cast<unsigned long long>(value_));
        return text;
    }

private:
    std::uint64_t value_ = 14695981039346656037ull;
};

#endif
