#pragma once
#include "sdr/audio/core/audio_types.hpp"
#include <vector>

namespace sdr::audio::devices {

std::vector<core::DeviceCapability> enumerate_output_devices();
std::vector<core::DeviceCapability> enumerate_input_devices();
core::DeviceCapability default_output_device();
core::DeviceCapability default_input_device();

} // namespace sdr::audio::devices
