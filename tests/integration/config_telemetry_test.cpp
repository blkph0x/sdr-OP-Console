#include "sdr/platform/config/app_config.hpp"
#include "sdr/platform/telemetry/telemetry_bus.hpp"

#include <cassert>

int main() {
    sdr::platform::config::ConfigService config;
    auto updated = config.current();
    updated.default_backend = "rtl";
    updated.stream_buffer_capacity = 65536;
    config.update(updated);

    sdr::platform::telemetry::TelemetryBus bus;
    bus.publish("config.updated", "test", "config updated for test");

    assert(config.current().default_backend == "rtl");
    assert(config.current().stream_buffer_capacity == 65536);
    assert(bus.size() == 1);
    assert(bus.snapshot().front().sequence == 1);
    return 0;
}
