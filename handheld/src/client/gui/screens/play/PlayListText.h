#pragma once

#include "../../../../locale/I18n.h"
#include <cstdint>
#include <cstdio>
#include <string>

namespace PlayListText {

inline std::string withNumber(const std::string& key, int64_t number) {
    return I18n::format(key, {std::to_string(number)});
}

inline std::string size(int64_t bytes) {
    const double megabytes = bytes / 1048576.0;
    const bool isGigabytes = megabytes >= 1024;
    char number[32];
    if (megabytes < 1)
        snprintf(number, sizeof(number), "%.2f", megabytes);
    else if (!isGigabytes)
        snprintf(number, sizeof(number), "%.1f", megabytes);
    else
        snprintf(number, sizeof(number), "%.3f", megabytes / 1024);
    return I18n::format(isGigabytes ? "playscreen.size.gigabytes" : "playscreen.size.megabytes", {number});
}

// Both times are in seconds; a world that was never played has the time 0
inline std::string lastPlayed(int64_t now, int64_t time) {
    const int64_t day = 24 * 60 * 60;
    const int64_t passed = now - time;
    if (time == 0) return "";
    if (passed < day) return I18n::get("playscreen.lastPlayed.today");
    if (passed < 2 * day) return I18n::get("playscreen.lastPlayed.yesterday");
    if (passed < 7 * day) return withNumber("playscreen.lastPlayed.daysAgo", passed / day);
    if (passed < 28 * day) return withNumber("playscreen.lastPlayed.weeksAgo", passed / (7 * day));
    return I18n::get("playscreen.lastPlayed.longAgo");
}

} // namespace PlayListText
