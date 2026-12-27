#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

// SHA-256 of FIPS 180-4
class Sha256
{
public:
    using Hash = std::array<unsigned char, 32>;
    static constexpr int BlockSize = 64;

    void add(std::span<const unsigned char> bytes);
    /// Nothing can be added after it
    Hash finish();

    static Hash of(std::span<const unsigned char> bytes);

private:
    void addBlock(const unsigned char* bytes);

    std::array<std::uint32_t, 8> state = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                          0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    // The bytes that wait for a whole block
    std::array<unsigned char, BlockSize> block = {};
    std::uint64_t length = 0;
};

// HMAC of RFC 2104: a hash that only the owner of the key can make
class HmacSha256
{
public:
    explicit HmacSha256(std::span<const unsigned char> key);

    Sha256::Hash of(std::span<const unsigned char> message) const;

private:
    // After the first block, which is the same for each message
    Sha256 inner, outer;
};

/// PBKDF2 of RFC 8018. The more iterations, the longer it takes to guess the password
Sha256::Hash deriveKey(std::string_view password, std::span<const unsigned char> salt, int iterations);
