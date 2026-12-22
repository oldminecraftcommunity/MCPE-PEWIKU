#ifndef LOG_H__
#define LOG_H__

#include <format>
#include <string_view>

enum class LogLevel { Verbose, Info, Warning, Error };

// Writes to stdout, on Android to logcat
void writeLog(LogLevel level, std::string_view format, std::format_args args);

// A disabled log still evaluates its arguments
template <bool isEnabled, class... Args>
void formatLog(LogLevel level, std::format_string<Args...> format, Args&&... args) {
	if constexpr (isEnabled)
		writeLog(level, format.get(), std::make_format_args(args...));
}

#if defined(ANDROID) ? defined(ANDROID_PUBLISH) : defined(PUBLISH)
inline constexpr bool IsLogEnabled = false;
#else
inline constexpr bool IsLogEnabled = true;
#endif

#define LOGV(...) formatLog<IsLogEnabled>(LogLevel::Verbose, __VA_ARGS__)
#define LOGI(...) formatLog<IsLogEnabled>(LogLevel::Info, __VA_ARGS__)
#define LOGW(...) formatLog<IsLogEnabled>(LogLevel::Warning, __VA_ARGS__)
#define LOGE(...) formatLog<IsLogEnabled>(LogLevel::Error, __VA_ARGS__)

#ifdef _DEBUG
#define LOGVV LOGV
#else
#define LOGVV(...) formatLog<false>(LogLevel::Verbose, __VA_ARGS__)
#endif

#endif /*LOG_H__*/
