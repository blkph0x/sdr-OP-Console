#pragma once
#include "sdr/devices/core/device_registry.hpp"
#include "sdr/platform/telemetry/telemetry_bus.hpp"
#include "sdr/streaming/core/stream_types.hpp"
#include <memory>

namespace sdr::streaming::core {

class StreamSession {
public:
    StreamSession(devices::core::DeviceRegistry& registry, devices::core::DeviceInfo info, StreamSessionConfig cfg, StreamWatchdogPolicy wp, platform::telemetry::TelemetryBus& bus);
    ~StreamSession();
    void start();
    void stop();
    void retune(double hz);
    devices::core::StreamReadResult read(dsp::core::ComplexBuffer& buffer);
    StreamPacket read_packet();
    const StreamSnapshot& snapshot() const noexcept { return snapshot_; }
    const StreamWatchdogStats& watchdog_stats() const noexcept { return watchdog_; }
private:
    void restart_stream();
    devices::core::DeviceRegistry& registry_;
    devices::core::DeviceInfo info_;
    StreamSessionConfig cfg_;
    StreamWatchdogPolicy policy_;
    platform::telemetry::TelemetryBus& bus_;
    std::unique_ptr<devices::core::IRadioDevice> dev_;
    std::unique_ptr<devices::core::IRxStream> rx_;
    StreamSnapshot snapshot_{};
    StreamWatchdogStats watchdog_{};
    std::uint64_t last_timestamp_{0};
};

class StreamService {
public:
    StreamService(devices::core::DeviceRegistry& registry, platform::telemetry::TelemetryBus& bus): registry_(registry), bus_(bus) {}
    std::shared_ptr<StreamSession> create_session(const devices::core::DeviceInfo& info, StreamSessionConfig cfg, StreamWatchdogPolicy wp = {});
private:
    devices::core::DeviceRegistry& registry_;
    platform::telemetry::TelemetryBus& bus_;
};

}
