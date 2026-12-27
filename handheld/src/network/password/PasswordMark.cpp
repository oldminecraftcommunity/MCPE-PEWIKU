#include "PasswordMark.h"

#include <random>
#include <string_view>

namespace {

void fillRandomly(std::span<unsigned char> bytes) {
    std::random_device random;
    std::uniform_int_distribution<int> byte(0, 255);
    for (unsigned char& b : bytes)
        b = static_cast<unsigned char>(byte(random));
}

PasswordMark::Key combine(PasswordMark::Key a, const PasswordMark::Key& b) {
    for (std::size_t i = 0; i < a.size(); ++i)
        a[i] ^= b[i];
    return a;
}

} // namespace

PasswordMark PasswordMark::make(const std::string& password, int iterations) {
    const Salt salt = makeSalt();
    return PasswordMark(salt, iterations, makeMark(makeKey(password, salt, iterations)));
}

PasswordMark::Salt PasswordMark::makeSalt() {
    Salt salt;
    fillRandomly(salt);
    return salt;
}

PasswordMark::Key PasswordMark::makeNonce() {
    Key nonce;
    fillRandomly(nonce);
    return nonce;
}

bool PasswordMark::isOf(const std::string& password) const {
    return makeMark(makeKey(password, salt, iterations)) == mark;
}

PasswordMark::Key PasswordMark::makeKey(const std::string& password, const Salt& salt, int iterations) {
    constexpr std::string_view Label = "Client Key";
    const HmacSha256 hmac(deriveKey(password, salt, iterations));
    return hmac.of({reinterpret_cast<const unsigned char*>(Label.data()), Label.size()});
}

PasswordMark::Key PasswordMark::makeMark(const Key& key) {
    return Sha256::of(key);
}

PasswordMark::Key PasswordMark::prove(const Key& key, std::span<const unsigned char> message) {
    return combine(key, HmacSha256(makeMark(key)).of(message));
}

bool PasswordMark::check(const Key& proof, std::span<const unsigned char> message) const {
    return makeMark(combine(proof, HmacSha256(mark).of(message))) == mark;
}
