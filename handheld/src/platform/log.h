#ifndef LOG_H__
#define LOG_H__

#include <format>
#include <string_view>

enum class LogLevel { Verbose, Info, Warning, Error };

// Writes to stdout, on Android to logcat
void writeLog(LogLevel level, std::string_view format, std::format_args args);

// A disabled log still evaluates its arguments
template <bool isEnabled = true, class... Args>
void formatLog(LogLevel level, std::format_string<Args...> format, Args&&... args) {
    if constexpr (isEnabled) writeLog(level, format.get(), std::make_format_args(args...));
}

#define LOGI(...) formatLog(LogLevel::Info, __VA_ARGS__)
#define LOGW(...) formatLog(LogLevel::Warning, __VA_ARGS__)
#define LOGE(...) formatLog(LogLevel::Error, __VA_ARGS__)

// Only in debug builds
#ifdef NDEBUG
#define LOGV(...) formatLog<false>(LogLevel::Verbose, __VA_ARGS__)
#else
#define LOGV(...) formatLog(LogLevel::Verbose, __VA_ARGS__)
#endif

#endif /*LOG_H__*/
