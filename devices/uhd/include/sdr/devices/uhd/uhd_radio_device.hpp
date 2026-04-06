#pragma once

#include "sdr/devices/core/device_info.hpp"
#include "sdr/devices/stub/stub_radio_device.hpp"

#include <memory>

namespace sdr::devices::uhd {

inline std::unique_ptr<sdr::devices::core::IRadioDevice> make_uhd_radio_device(const sdr::devices::core::DeviceInfo& info) {
    return std::make_unique<sdr::devices::stub::StubRadioDevice>(info, "Ettus UHD/USRP");
}

} // namespace sdr::devices::uhd
