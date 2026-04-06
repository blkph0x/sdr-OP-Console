#pragma once

#include "sdr/devices/core/device_info.hpp"
#include "sdr/devices/stub/stub_radio_device.hpp"

#include <memory>

namespace sdr::devices::lime {

inline std::unique_ptr<sdr::devices::core::IRadioDevice> make_lime_radio_device(const sdr::devices::core::DeviceInfo& info) {
    return std::make_unique<sdr::devices::stub::StubRadioDevice>(info, "Lime Microsystems");
}

} // namespace sdr::devices::lime
