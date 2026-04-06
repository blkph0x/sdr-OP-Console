#include "sdr/devices/core/device_registry.hpp"
#include "sdr/dsp/core/complex_buffer.hpp"
#include "sdr/platform/telemetry/telemetry_bus.hpp"
#include "sdr/streaming/core/stream_service.hpp"

#include <complex>
#include <iostream>
#include <memory>
#include <span>
#include <stdexcept>

namespace {
using namespace sdr;

class FlakyRxStream final : public devices::core::IRxStream {
public:
    explicit FlakyRxStream(std::size_t& read_count) : read_count_(read_count) {}

    void start() override { running_ = true; }
    void stop() noexcept override { running_ = false; }

    devices::core::StreamReadResult read(std::span<std::complex<float>> destination) override {
        devices::core::StreamReadResult result;
        if (!running_) {
            return result;
        }

        ++read_count_;
        if (read_count_ <= 2) {
            return result; // force watchdog restart
        }

        const auto count = std::min<std::size_t>(destination.size(), 8);
        for (std::size_t i = 0; i < count; ++i) {
            destination[i] = {1.0f, 0.0f};
        }
        result.samples_read = count;
        result.hardware_timestamp = static_cast<std::uint64_t>(100 + read_count_);
        return result;
    }

private:
    bool running_ {false};
    std::size_t& read_count_;
};

class FlakyRadioDevice final : public devices::core::IRadioDevice {
public:
    explicit FlakyRadioDevice(devices::core::DeviceInfo info) : info_(std::move(info)) {}

    std::string id() const override { return info_.id; }
    devices::core::DeviceCapability capability() const override { return {}; }
    void open() override { open_ = true; }
    void close() noexcept override { open_ = false; }
    void set_center_frequency(double) override {}
    void set_sample_rate(double) override {}
    void set_bandwidth(double) override {}
    void set_gain(std::string_view, double) override {}

    std::unique_ptr<devices::core::IRxStream> create_rx_stream() override {
        if (!open_) {
            throw std::runtime_error("device not open");
        }
        return std::make_unique<FlakyRxStream>(read_count_);
    }

private:
    devices::core::DeviceInfo info_;
    bool open_ {false};
    std::size_t read_count_ {0};
};

std::unique_ptr<devices::core::IRadioDevice> make_flaky_device(const devices::core::DeviceInfo& info) {
    return std::make_unique<FlakyRadioDevice>(info);
}
} // namespace

int main() {
    devices::core::DeviceRegistry registry;
    platform::telemetry::TelemetryBus telemetry_bus;
    registry.register_factory("flaky", make_flaky_device);

    streaming::core::StreamService service(registry, telemetry_bus);
    auto session = service.create_session(
        devices::core::DeviceInfo {.id = "flaky-001", .backend = "flaky", .model = "Flaky", .serial = "F001"},
        streaming::core::StreamSessionConfig {.backend_name = "flaky", .read_batch_size = 32},
        streaming::core::StreamWatchdogPolicy {.max_consecutive_empty_reads = 2, .max_restart_attempts = 2});

    session->start();

    dsp::core::ComplexBuffer buffer(32);
    auto first = session->read(buffer);
    if (first.samples_read != 0) {
        std::cerr << "expected first read to be empty\n";
        return 1;
    }

    auto second = session->read(buffer);
    if (second.samples_read != 0 || !session->watchdog_stats().last_read_triggered_restart) {
        std::cerr << "expected second empty read to trigger restart\n";
        return 1;
    }

    auto third = session->read(buffer);
    if (third.samples_read == 0) {
        std::cerr << "expected samples after restart\n";
        return 1;
    }

    const auto snapshot = session->snapshot();
    if (snapshot.restart_count != 1 || snapshot.state != streaming::core::StreamSessionState::streaming) {
        std::cerr << "unexpected snapshot after watchdog restart\n";
        return 1;
    }

    session->stop();
    return 0;
}
