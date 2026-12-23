#include "log.h"

#ifdef ANDROID
#include <android/log.h>
#else
#include <cstdio>
#endif

void writeLog(LogLevel level, std::string_view format, std::format_args args) {
    const std::string text = std::vformat(format, args);
#ifdef ANDROID
    constexpr android_LogPriority Priorities[] = {
        ANDROID_LOG_VERBOSE,
        ANDROID_LOG_INFO,
        ANDROID_LOG_WARN,
        ANDROID_LOG_ERROR,
    };
    __android_log_write(Priorities[static_cast<int>(level)], "Pewiku", text.c_str());
#else
    std::fwrite(text.data(), 1, text.size(), stdout);
#endif
}
