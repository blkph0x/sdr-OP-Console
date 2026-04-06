#pragma once

#include "sdr/devices/core/iradio_device.hpp"
#include "sdr/devices/soapy/soapy_live_backend.hpp"

#include <complex>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace sdr::devices::soapy {

class SoapyRadioDevice final : public sdr::devices::core::IRadioDevice {
public:
    explicit SoapyRadioDevice(sdr::devices::core::DeviceInfo info) : info_(std::move(info)) {}
    ~SoapyRadioDevice() override { close(); }

    [[nodiscard]] std::string id() const override { return info_.id; }

    [[nodiscard]] sdr::devices::core::DeviceCapability capability() const override {
        return {
            .backend = info_.backend,
            .manufacturer = "SoapySDR",
            .model = info_.model,
            .serial = info_.serial,
            .rx_supported = true,
            .tx_supported = false,
            .supports_timestamps = false,
            .supported_sample_rates = {250'000.0, 1'000'000.0, 2'000'000.0, 10'000'000.0},
            .supported_bandwidths = {200'000.0, 1'500'000.0, 5'000'000.0},
            .gain_stages = {"LNA"},
            .antenna_ports = {"RX"},
        };
    }

    void open() override {
        if (opened_) return;
        if (!api_.load() || !api_.can_stream()) {
            throw std::runtime_error("SoapySDR live backend unavailable");
        }
        const auto device_args = info_.id.empty() ? nullptr : info_.id.c_str();
        device_ = api_.make_device(device_args);
        if (device_ == nullptr && device_args != nullptr) {
            device_ = api_.make_device(nullptr);
        }
        if (device_ == nullptr) {
            throw std::runtime_error("failed to create SoapySDR device");
        }
        if (!api_.configure(device_, center_frequency_hz_, sample_rate_sps_, bandwidth_hz_)) {
            api_.unmake_device(device_);
            device_ = nullptr;
            throw std::runtime_error("failed to configure SoapySDR device");
        }
        opened_ = true;
    }

    void close() noexcept override {
        opened_ = false;
        if (device_ != nullptr) {
            api_.unmake_device(device_);
            device_ = nullptr;
        }
        api_.unload();
    }

    void set_center_frequency(double hz) override {
        center_frequency_hz_ = hz;
        if (opened_) {
            if (!api_.configure(device_, center_frequency_hz_, sample_rate_sps_, bandwidth_hz_)) {
                throw std::runtime_error("failed to apply SoapySDR center frequency");
            }
        }
    }

    void set_sample_rate(double samples_per_second) override {
        sample_rate_sps_ = samples_per_second;
        if (opened_) {
            if (!api_.configure(device_, center_frequency_hz_, sample_rate_sps_, bandwidth_hz_)) {
                throw std::runtime_error("failed to apply SoapySDR sample rate");
            }
        }
    }

    void set_bandwidth(double hz) override {
        bandwidth_hz_ = hz;
        if (opened_) {
            if (!api_.configure(device_, center_frequency_hz_, sample_rate_sps_, bandwidth_hz_)) {
                throw std::runtime_error("failed to apply SoapySDR bandwidth");
            }
        }
    }

    void set_gain(std::string_view, double) override {}

    std::unique_ptr<sdr::devices::core::IRxStream> create_rx_stream() override {
        if (!opened_ || device_ == nullptr) {
            throw std::runtime_error("SoapySDR device must be open before creating RX stream");
        }
        return std::make_unique<SoapyRxStream>(*this);
    }

private:
    class SoapyRxStream final : public sdr::devices::core::IRxStream {
    public:
        explicit SoapyRxStream(SoapyRadioDevice& parent) : parent_(parent) {}
        ~SoapyRxStream() override { stop(); }

        void start() override {
            if (started_) return;
            stream_ = parent_.api_.create_rx_stream(parent_.device_);
            if (stream_ == nullptr) {
                throw std::runtime_error("failed to create SoapySDR RX stream");
            }
            if (!parent_.api_.activate(stream_)) {
                parent_.api_.close_stream(parent_.device_, stream_);
                stream_ = nullptr;
                throw std::runtime_error("failed to activate SoapySDR RX stream");
            }
            started_ = true;
        }

        void stop() noexcept override {
            if (!started_) return;
            parent_.api_.deactivate(stream_);
            parent_.api_.close_stream(parent_.device_, stream_);
            stream_ = nullptr;
            started_ = false;
        }

        [[nodiscard]] sdr::devices::core::StreamReadResult read(std::span<std::complex<float>> destination) override {
            sdr::devices::core::StreamReadResult result;
            if (!started_ || stream_ == nullptr || destination.empty()) return result;

            std::size_t total_read = 0;
            constexpr int kMaxAttempts = 4;
            for (int attempt = 0; attempt < kMaxAttempts && total_read < destination.size(); ++attempt) {
                auto slice = destination.subspan(total_read);
                const auto chunk = parent_.api_.read_cf32(stream_, slice, 50'000);
                if (chunk == 0U) {
                    if (total_read > 0U) break;
                    continue;
                }
                total_read += chunk;
                if (chunk == slice.size()) break;
            }

            result.samples_read = total_read;
            if (total_read > 0U) {
                timestamp_ += static_cast<std::uint64_t>(total_read);
                result.hardware_timestamp = timestamp_;
            }
            return result;
        }

    private:
        SoapyRadioDevice& parent_;
        SoapyLiveApi::StreamHandle* stream_ {nullptr};
        bool started_ {false};
        std::uint64_t timestamp_ {0};
    };

    sdr::devices::core::DeviceInfo info_;
    SoapyLiveApi api_;
    SoapyLiveApi::DeviceHandle* device_ {nullptr};
    bool opened_ {false};
    double center_frequency_hz_ {100'000'000.0};
    double sample_rate_sps_ {2'000'000.0};
    double bandwidth_hz_ {1'500'000.0};
};

inline std::unique_ptr<sdr::devices::core::IRadioDevice> make_soapy_live_radio_device(const sdr::devices::core::DeviceInfo& info) {
    return std::make_unique<SoapyRadioDevice>(info);
}

} // namespace sdr::devices::soapy
