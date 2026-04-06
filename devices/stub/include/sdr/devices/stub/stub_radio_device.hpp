#pragma once

#include "sdr/devices/core/iradio_device.hpp"

#include <complex>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace sdr::devices::stub {

class StubRadioDevice final : public sdr::devices::core::IRadioDevice {
public:
    StubRadioDevice(sdr::devices::core::DeviceInfo info, std::string manufacturer)
        : info_(std::move(info)), manufacturer_(std::move(manufacturer)) {}

    [[nodiscard]] std::string id() const override { return info_.id; }

    [[nodiscard]] sdr::devices::core::DeviceCapability capability() const override {
        return {
            .backend = info_.backend,
            .manufacturer = manufacturer_,
            .model = info_.model,
            .serial = info_.serial,
            .rx_supported = true,
            .tx_supported = false,
            .supports_timestamps = false,
            .supported_sample_rates = {1'000'000.0, 2'000'000.0},
            .supported_bandwidths = {200'000.0, 1'500'000.0},
            .gain_stages = {"LNA"},
            .antenna_ports = {"RX"},
        };
    }

    void open() override { opened_ = true; }
    void close() noexcept override { opened_ = false; }
    void set_center_frequency(double hz) override { center_frequency_hz_ = hz; }
    void set_sample_rate(double samples_per_second) override { sample_rate_sps_ = samples_per_second; }
    void set_bandwidth(double hz) override { bandwidth_hz_ = hz; }
    void set_gain(std::string_view, double) override {}

    std::unique_ptr<sdr::devices::core::IRxStream> create_rx_stream() override {
        throw std::runtime_error("stub backend is present for scaffolding only: " + info_.backend);
    }

private:
    sdr::devices::core::DeviceInfo info_;
    std::string manufacturer_;
    bool opened_ {false};
    double center_frequency_hz_ {0.0};
    double sample_rate_sps_ {0.0};
    double bandwidth_hz_ {0.0};
};

inline std::unique_ptr<sdr::devices::core::IRadioDevice> make_rtl_radio_device(const sdr::devices::core::DeviceInfo& info) {
    return std::make_unique<StubRadioDevice>(info, "RTL-SDR");
}
inline std::unique_ptr<sdr::devices::core::IRadioDevice> make_airspy_radio_device(const sdr::devices::core::DeviceInfo& info) {
    return std::make_unique<StubRadioDevice>(info, "Airspy");
}
inline std::unique_ptr<sdr::devices::core::IRadioDevice> make_hackrf_radio_device(const sdr::devices::core::DeviceInfo& info) {
    return std::make_unique<StubRadioDevice>(info, "Great Scott Gadgets");
}
inline std::unique_ptr<sdr::devices::core::IRadioDevice> make_soapy_radio_device(const sdr::devices::core::DeviceInfo& info) {
    return std::make_unique<StubRadioDevice>(info, "SoapySDR");
}

} // namespace sdr::devices::stub
