#include "GuestFeatures.h"

#include <charconv>
#include <string_view>

namespace {

constexpr std::string_view Prefix = "Pewiku:";
constexpr int WorldInfo = 1;
constexpr int Passwords = 2;

} // namespace

std::string GuestFeatures::write() const {
    return std::string(Prefix) +
           std::to_string((knowsWorldInfo ? WorldInfo : 0) + (canAnswerPasswords ? Passwords : 0));
}

GuestFeatures GuestFeatures::read(const std::string& realmsData) {
    if (!realmsData.starts_with(Prefix)) return {};
    int features = 0;
    std::from_chars(realmsData.data() + Prefix.size(), realmsData.data() + realmsData.size(), features);
    return {(features & WorldInfo) != 0, (features & Passwords) != 0};
}
