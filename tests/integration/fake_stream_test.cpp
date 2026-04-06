#include "sdr/devices/fake/fake_radio_device.hpp"

#include <cassert>
#include <complex>
#include <span>
#include <thread>
#include <vector>

namespace devices = sdr::devices::core;

int main() {
    devices::DeviceInfo info {
        .id = "fake-002",
        .backend = "fake",
        .model = "Synthetic SDR",
        .serial = "SIM0002"
    };

    auto device = sdr::devices::fake::make_fake_radio_device(info);
    device->open();
    auto stream = device->create_rx_stream();
    stream->start();
    std::this_thread::sleep_for(std::chrono::milliseconds(5));

    std::vector<std::complex<float>> samples(1024);
    auto result = stream->read(std::span<std::complex<float>>(samples.data(), samples.size()));

    stream->stop();
    device->close();

    assert(result.samples_read > 0);
    assert(result.hardware_timestamp >= result.samples_read);
    return 0;
}
