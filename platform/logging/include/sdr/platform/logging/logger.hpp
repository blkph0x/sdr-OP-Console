#pragma once

#include <mutex>
#include <string>
#include <string_view>

namespace sdr::platform::logging {

enum class LogLevel {
    trace,
    debug,
    info,
    warning,
    error,
    critical
};

class Logger {
public:
    static Logger& instance();

    void log(LogLevel level, std::string_view component, std::string_view message);

private:
    Logger() = default;
    [[nodiscard]] static std::string to_string(LogLevel level);

    std::mutex mutex_;
};

} // namespace sdr::platform::logging
