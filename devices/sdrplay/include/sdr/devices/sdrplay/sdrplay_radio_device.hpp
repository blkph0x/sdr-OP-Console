#pragma once

#include "sdr/devices/core/device_info.hpp"
#include "sdr/devices/stub/stub_radio_device.hpp"

#include <memory>

namespace sdr::devices::sdrplay {

inline std::unique_ptr<sdr::devices::core::IRadioDevice> make_sdrplay_radio_device(const sdr::devices::core::DeviceInfo& info) {
    return std::make_unique<sdr::devices::stub::StubRadioDevice>(info, "SDRplay");
}

} // namespace sdr::devices::sdrplay
