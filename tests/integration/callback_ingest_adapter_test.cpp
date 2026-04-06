#include "sdr/platform/telemetry/telemetry_bus.hpp"
#include "sdr/streaming/ingest/callback_ingest_adapter.hpp"

#include <cassert>
#include <cstdint>
#include <vector>

int main() {
    sdr::platform::telemetry::TelemetryBus telemetry_bus;
    sdr::streaming::ingest::CallbackIngestAdapter adapter(1, &telemetry_bus);

    const std::vector<std::int16_t> raw_samples {
        32767, 0,
        0, 32767,
        -32768, 0,
        0, -32768
    };

    const auto first_ok = adapter.ingest_int16_interleaved(raw_samples, 100U);
    const auto second_ok = adapter.ingest_int16_interleaved(raw_samples, 200U);

    assert(first_ok);
    assert(!second_ok);
    assert(adapter.dropped_packet_count() == 1U);

    const auto packet = adapter.pop_packet();
    assert(packet != nullptr);
    assert(packet->metadata.packet_sequence == 1U);
    assert(packet->metadata.sample_count == 4U);
    assert(packet->metadata.first_sample_timestamp == 100U);
    assert(packet->metadata.last_sample_timestamp == 103U);
    assert(packet->samples.span()[0].real() > 0.9F);

    const auto events = telemetry_bus.snapshot();
    assert(!events.empty());

    return 0;
}
