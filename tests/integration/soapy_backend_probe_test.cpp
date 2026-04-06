#include "sdr/devices/soapy/soapy_dynamic_backend.hpp"

#include <cassert>
#include <iostream>

int main() {
    sdr::devices::soapy::SoapyBackend backend;
    const auto available = backend.probe();
    if (!available) {
        std::cout << "soapy backend not present; clean fallback verified\n";
        return 0;
    }

    const auto devices = backend.enumerate_devices();
    for (const auto& info : devices) {
        assert(info.backend == "soapy");
        auto radio = backend.create_radio(info);
        assert(radio != nullptr);
    }
    std::cout << "soapy backend probe test passed\n";
    return 0;
}
