#include "sdr/platform/logging/logger.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>

namespace sdr::platform::logging {

Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

void Logger::log(LogLevel level, std::string_view component, std::string_view message) {
    const auto now = std::chrono::system_clock::now();
    const auto time = std::chrono::system_clock::to_time_t(now);

    std::lock_guard lock(mutex_);
    std::cout << std::put_time(std::localtime(&time), "%F %T")
              << " [" << to_string(level) << "]"
              << " [" << component << "] "
              << message << '\n';
}

std::string Logger::to_string(LogLevel level) {
    switch (level) {
        case LogLevel::trace: return "trace";
        case LogLevel::debug: return "debug";
        case LogLevel::info: return "info";
        case LogLevel::warning: return "warning";
        case LogLevel::error: return "error";
        case LogLevel::critical: return "critical";
    }
    return "unknown";
}

} // namespace sdr::platform::logging
