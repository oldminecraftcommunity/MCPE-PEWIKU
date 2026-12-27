#include "Sha256.h"

#include <algorithm>
#include <bit>
#include <vector>

namespace {

constexpr std::array<std::uint32_t, 64> RoundConstants = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

std::uint32_t mix(std::uint32_t x, int a, int b, int c) {
    return std::rotr(x, a) ^ std::rotr(x, b) ^ std::rotr(x, c);
}

} // namespace

void Sha256::add(std::span<const unsigned char> bytes) {
    std::size_t filled = length % BlockSize;
    length += bytes.size();
    while (!bytes.empty()) {
        const std::size_t count = (std::min)(bytes.size(), BlockSize - filled);
        std::copy_n(bytes.begin(), count, block.begin() + filled);
        bytes = bytes.subspan(count);
        filled += count;
        if (filled < BlockSize) return;
        addBlock(block.data());
        filled = 0;
    }
}

Sha256::Hash Sha256::finish() {
    const std::uint64_t bits = length * 8;
    const unsigned char one = 0x80, zero = 0;
    add({&one, 1});
    while (length % BlockSize != BlockSize - 8)
        add({&zero, 1});
    std::array<unsigned char, 8> size;
    for (int i = 0; i < 8; ++i)
        size[i] = static_cast<unsigned char>(bits >> (56 - 8 * i));
    add(size);

    Hash hash;
    for (std::size_t i = 0; i < hash.size(); ++i)
        hash[i] = static_cast<unsigned char>(state[i / 4] >> (24 - 8 * (i % 4)));
    return hash;
}

Sha256::Hash Sha256::of(std::span<const unsigned char> bytes) {
    Sha256 sha;
    sha.add(bytes);
    return sha.finish();
}

void Sha256::addBlock(const unsigned char* bytes) {
    std::array<std::uint32_t, 64> words;
    for (int i = 0; i < 16; ++i) {
        const unsigned char* b = bytes + i * 4;
        words[i] = std::uint32_t(b[0]) << 24 | std::uint32_t(b[1]) << 16 | std::uint32_t(b[2]) << 8 | b[3];
    }
    for (int i = 16; i < 64; ++i) {
        const std::uint32_t s0 = std::rotr(words[i - 15], 7) ^ std::rotr(words[i - 15], 18) ^ (words[i - 15] >> 3);
        const std::uint32_t s1 = std::rotr(words[i - 2], 17) ^ std::rotr(words[i - 2], 19) ^ (words[i - 2] >> 10);
        words[i] = words[i - 16] + s0 + words[i - 7] + s1;
    }

    auto [a, b, c, d, e, f, g, h] = state;
    for (int i = 0; i < 64; ++i) {
        const std::uint32_t t1 = h + mix(e, 6, 11, 25) + ((e & f) ^ (~e & g)) + RoundConstants[i] + words[i];
        const std::uint32_t t2 = mix(a, 2, 13, 22) + ((a & b) ^ (a & c) ^ (b & c));
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    const std::array<std::uint32_t, 8> result = {a, b, c, d, e, f, g, h};
    for (std::size_t i = 0; i < state.size(); ++i)
        state[i] += result[i];
}

HmacSha256::HmacSha256(std::span<const unsigned char> key) {
    std::array<unsigned char, Sha256::BlockSize> innerPad = {}, outerPad;
    if (key.size() > innerPad.size()) {
        const Sha256::Hash hash = Sha256::of(key);
        std::copy(hash.begin(), hash.end(), innerPad.begin());
    } else {
        std::copy(key.begin(), key.end(), innerPad.begin());
    }
    for (std::size_t i = 0; i < innerPad.size(); ++i) {
        outerPad[i] = innerPad[i] ^ 0x5c;
        innerPad[i] ^= 0x36;
    }
    inner.add(innerPad);
    outer.add(outerPad);
}

Sha256::Hash HmacSha256::of(std::span<const unsigned char> message) const {
    Sha256 first = inner, second = outer;
    first.add(message);
    second.add(first.finish());
    return second.finish();
}

Sha256::Hash deriveKey(std::string_view password, std::span<const unsigned char> salt, int iterations) {
    const HmacSha256 hmac({reinterpret_cast<const unsigned char*>(password.data()), password.size()});
    std::vector<unsigned char> start(salt.begin(), salt.end());
    // The number of the block of the key, there is only one
    start.insert(start.end(), {0, 0, 0, 1});

    Sha256::Hash step = hmac.of(start), key = step;
    for (int i = 1; i < iterations; ++i) {
        step = hmac.of(step);
        for (std::size_t j = 0; j < key.size(); ++j)
            key[j] ^= step[j];
    }
    return key;
}
