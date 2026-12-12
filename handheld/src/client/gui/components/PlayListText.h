#pragma once

#include "../../../locale/I18n.h"
#include "../../../util/StringUtils.h"
#include <cstdint>
#include <cstdio>
#include <string>

namespace PlayListText {

inline std::string withNumber(const std::string& key, int64_t number) {
	std::string text = I18n::get(key);
	return Util::stringReplace(text, "%1", std::to_string(number));
}

inline std::string size(int64_t bytes) {
	const double megabytes = bytes / 1048576.0;
	char text[32];
	if (megabytes < 1) snprintf(text, sizeof(text), "%.2f MB", megabytes);
	else if (megabytes < 1024) snprintf(text, sizeof(text), "%.1f MB", megabytes);
	else snprintf(text, sizeof(text), "%.3f GB", megabytes / 1024);
	return text;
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

}
