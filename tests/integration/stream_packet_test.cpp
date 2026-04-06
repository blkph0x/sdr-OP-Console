#include "sdr/devices/core/device_registry.hpp"
#include "sdr/devices/fake/fake_radio_device.hpp"
#include "sdr/platform/telemetry/telemetry_bus.hpp"
#include "sdr/streaming/core/stream_service.hpp"

#include <cassert>
#include <thread>

int main() {
    sdr::devices::core::DeviceRegistry registry;
    registry.register_factory("fake", sdr::devices::fake::make_fake_radio_device);

    sdr::platform::telemetry::TelemetryBus telemetry_bus;
    sdr::streaming::core::StreamService stream_service(registry, telemetry_bus);

    sdr::devices::core::DeviceInfo info {
        .id = "fake-001",
        .backend = "fake",
        .model = "Synthetic SDR",
        .serial = "SIM0001"
    };

    auto session = stream_service.create_session(
        info,
        sdr::streaming::core::StreamSessionConfig {
            .backend_name = "fake",
            .read_batch_size = 1024,
        });

    session->start();
    std::this_thread::sleep_for(std::chrono::milliseconds(5));

    auto first = session->read_packet();
    for (int i = 0; i < 5 && first.metadata.sample_count == 0; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
        first = session->read_packet();
    }
    auto second = session->read_packet();
    for (int i = 0; i < 5 && second.metadata.sample_count == 0; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
        second = session->read_packet();
    }

    assert(first.metadata.sample_count > 0);
    assert(second.metadata.sample_count > 0);
    assert(first.metadata.first_sample_timestamp <= first.metadata.last_sample_timestamp);
    assert(second.metadata.first_sample_timestamp <= second.metadata.last_sample_timestamp);
    assert(second.metadata.first_sample_timestamp == first.metadata.last_sample_timestamp + 1U);
    assert(second.metadata.packet_sequence == first.metadata.packet_sequence + 1U);

    const auto snapshot = session->snapshot();
    assert(snapshot.packet_count >= 2U);

    session->stop();
    return 0;
}
