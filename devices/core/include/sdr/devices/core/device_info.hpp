#pragma once

#include <string>

namespace sdr::devices::core {

struct DeviceInfo {
    std::string id;
    std::string backend;
    std::string model;
    std::string serial;
};

} // namespace sdr::devices::core
