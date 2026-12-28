#include "GuestFeatures.h"

#include <charconv>
#include <string_view>

namespace {

constexpr std::string_view Prefix = "Pewiku:";
constexpr int WorldInfo = 1;
constexpr int Passwords = 2;
constexpr int Notices = 4;

} // namespace

std::string GuestFeatures::write() const {
    const int features =
        (knowsWorldInfo ? WorldInfo : 0) + (canAnswerPasswords ? Passwords : 0) + (knowsNotices ? Notices : 0);
    return std::string(Prefix) + std::to_string(features);
}

GuestFeatures GuestFeatures::read(const std::string& realmsData) {
    if (!realmsData.starts_with(Prefix)) return {};
    int features = 0;
    std::from_chars(realmsData.data() + Prefix.size(), realmsData.data() + realmsData.size(), features);
    return {(features & WorldInfo) != 0, (features & Passwords) != 0, (features & Notices) != 0};
}
