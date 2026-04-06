#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace sdr::platform::telemetry {

struct TelemetryEvent {
    std::string name;
    std::string component;
    std::string message;
    std::uint64_t sequence {0};
};

class TelemetryBus {
public:
    void publish(std::string_view name, std::string_view component, std::string_view message);
    [[nodiscard]] std::vector<TelemetryEvent> snapshot() const;
    [[nodiscard]] std::size_t size() const noexcept;

private:
    mutable std::mutex mutex_;
    std::vector<TelemetryEvent> events_;
    std::uint64_t next_sequence_ {1};
};

} // namespace sdr::platform::telemetry
