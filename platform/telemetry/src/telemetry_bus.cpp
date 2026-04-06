#include "sdr/platform/telemetry/telemetry_bus.hpp"

namespace sdr::platform::telemetry {

void TelemetryBus::publish(std::string_view name, std::string_view component, std::string_view message) {
    std::lock_guard lock(mutex_);
    events_.push_back(TelemetryEvent {
        .name = std::string(name),
        .component = std::string(component),
        .message = std::string(message),
        .sequence = next_sequence_++
    });
}

std::vector<TelemetryEvent> TelemetryBus::snapshot() const {
    std::lock_guard lock(mutex_);
    return events_;
}

std::size_t TelemetryBus::size() const noexcept {
    std::lock_guard lock(mutex_);
    return events_.size();
}

} // namespace sdr::platform::telemetry
