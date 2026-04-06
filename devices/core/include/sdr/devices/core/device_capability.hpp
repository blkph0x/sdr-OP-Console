#pragma once

#include <string>
#include <vector>

namespace sdr::devices::core {

struct DeviceCapability {
    std::string backend;
    std::string manufacturer;
    std::string model;
    std::string serial;
    bool rx_supported {true};
    bool tx_supported {false};
    bool supports_timestamps {false};
    std::vector<double> supported_sample_rates;
    std::vector<double> supported_bandwidths;
    std::vector<std::string> gain_stages;
    std::vector<std::string> antenna_ports;
};

} // namespace sdr::devices::core
