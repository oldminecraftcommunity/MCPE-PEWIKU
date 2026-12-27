#pragma once

#include <array>
#include <span>
#include <string>

#include "../../util/Sha256.h"

// How a password is checked without sending it, as in SCRAM-SHA-256 (RFC 5802 and RFC 7677). The device of a player
// makes a key from the password and keeps only the key. The host keeps the mark of the key: it is enough to check
// a proof, but not to make one
class PasswordMark
{
public:
    using Key = Sha256::Hash;
    using Salt = std::array<unsigned char, 16>;

    static constexpr int UsualIterations = 100000;
    // A host cannot make a device count longer
    static constexpr int MaxIterations = 1000000;

    PasswordMark() = default;
    PasswordMark(const Salt& salt, int iterations, const Key& mark) : salt(salt), iterations(iterations), mark(mark) {}
    /// With a new salt
    static PasswordMark make(const std::string& password, int iterations = UsualIterations);
    static Salt makeSalt();
    /// So that an answer cannot be used again
    static Key makeNonce();

    bool isOf(const std::string& password) const;

    static Key makeKey(const std::string& password, const Salt& salt, int iterations);
    static Key makeMark(const Key& key);
    /// @param message The nonces of both sides
    static Key prove(const Key& key, std::span<const unsigned char> message);
    bool check(const Key& proof, std::span<const unsigned char> message) const;

    Salt salt = {};
    int iterations = UsualIterations;
    Key mark = {};
};
