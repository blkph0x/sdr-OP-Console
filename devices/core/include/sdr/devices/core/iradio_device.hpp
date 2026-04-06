#pragma once

#include "sdr/devices/core/device_capability.hpp"

#include <complex>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace sdr::devices::core {

struct StreamReadResult {
    std::size_t samples_read {0};
    bool overflowed {false};
    std::uint64_t hardware_timestamp {0};
};

class IRxStream {
public:
    virtual ~IRxStream() = default;
    virtual void start() = 0;
    virtual void stop() noexcept = 0;
    virtual StreamReadResult read(std::span<std::complex<float>> destination) = 0;
};

class IRadioDevice {
public:
    virtual ~IRadioDevice() = default;

    virtual std::string id() const = 0;
    virtual DeviceCapability capability() const = 0;
    virtual void open() = 0;
    virtual void close() noexcept = 0;

    virtual void set_center_frequency(double hz) = 0;
    virtual void set_sample_rate(double samples_per_second) = 0;
    virtual void set_bandwidth(double hz) = 0;
    virtual void set_gain(std::string_view stage, double value) = 0;

    virtual std::unique_ptr<IRxStream> create_rx_stream() = 0;
};

} // namespace sdr::devices::core
