#include "sdr/devices/rtl/rtl_dynamic_backend.hpp"

#include <iostream>

int main() {
    sdr::devices::rtl::RtlBackend backend;
    const auto available = backend.available();
    const auto devices = backend.discover_devices();

    if (available && devices.empty()) {
        std::cout << "RTL library loaded but no devices present\n";
        return 0;
    }

    if (!available && !devices.empty()) {
        std::cerr << "devices cannot be discovered when backend is unavailable\n";
        return 1;
    }

    if (!devices.empty()) {
        const auto radio = backend.create_device(devices.front());
        if (radio->capability().backend != "rtl") {
            std::cerr << "wrong backend mapping\n";
            return 1;
        }
    }

    return 0;
}
