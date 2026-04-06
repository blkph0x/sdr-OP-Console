#include "sdr/devices/core/device_registry.hpp"
#include "sdr/devices/fake/fake_radio_device.hpp"

#include <cassert>

namespace devices = sdr::devices::core;

int main() {
    devices::DeviceRegistry registry;
    registry.register_factory("fake", sdr::devices::fake::make_fake_radio_device);

    devices::DeviceInfo info {
        .id = "fake-001",
        .backend = "fake",
        .model = "Synthetic SDR",
        .serial = "SIM0001"
    };

    auto device = registry.create("fake", info);
    assert(device != nullptr);
    assert(device->id() == "fake-001");
    assert(device->capability().backend == "fake");
    return 0;
}
