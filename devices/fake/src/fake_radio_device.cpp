#include "sdr/devices/fake/fake_radio_device.hpp"

#include <chrono>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <thread>

namespace sdr::devices::fake {
namespace {
constexpr std::size_t kRingCapacity = 1 << 16;
constexpr std::size_t kProducerBatch = 2048;
constexpr double kToneOffsetHz = 125'000.0;
}

FakeRadioDevice::FakeRadioDevice(sdr::devices::core::DeviceInfo info) : info_(std::move(info)) {}
FakeRadioDevice::~FakeRadioDevice() { close(); }

std::string FakeRadioDevice::id() const { return info_.id; }

sdr::devices::core::DeviceCapability FakeRadioDevice::capability() const {
    sdr::devices::core::DeviceCapability capability;
    capability.backend = info_.backend;
    capability.manufacturer = "OpenAI Synthetic";
    capability.model = info_.model;
    capability.serial = info_.serial;
    capability.rx_supported = true;
    capability.tx_supported = false;
    capability.supports_timestamps = true;
    capability.supported_sample_rates = {250'000.0, 1'000'000.0, 2'000'000.0, 10'000'000.0};
    capability.supported_bandwidths = {200'000.0, 1'500'000.0, 5'000'000.0};
    capability.gain_stages = {"LNA", "VGA"};
    capability.antenna_ports = {"RX"};
    return capability;
}

void FakeRadioDevice::open() {
    opened_ = true;
}

void FakeRadioDevice::close() noexcept {
    opened_ = false;
}

void FakeRadioDevice::set_center_frequency(double hz) { center_frequency_hz_ = hz; }
void FakeRadioDevice::set_sample_rate(double samples_per_second) { sample_rate_sps_ = samples_per_second; }
void FakeRadioDevice::set_bandwidth(double hz) { bandwidth_hz_ = hz; }
void FakeRadioDevice::set_gain(std::string_view, double) {}

std::unique_ptr<sdr::devices::core::IRxStream> FakeRadioDevice::create_rx_stream() {
    if (!opened_) {
        throw std::runtime_error("device must be opened before creating a stream");
    }
    return std::make_unique<FakeRxStream>(*this);
}

FakeRadioDevice::FakeRxStream::FakeRxStream(FakeRadioDevice& parent) : parent_(parent), ring_(kRingCapacity) {}
FakeRadioDevice::FakeRxStream::~FakeRxStream() { stop(); }

void FakeRadioDevice::FakeRxStream::start() {
    if (running_.exchange(true)) {
        return;
    }
    producer_ = std::thread(&FakeRxStream::producer_loop, this);
}

void FakeRadioDevice::FakeRxStream::stop() noexcept {
    if (!running_.exchange(false)) {
        return;
    }
    if (producer_.joinable()) {
        producer_.join();
    }
}

sdr::devices::core::StreamReadResult FakeRadioDevice::FakeRxStream::read(std::span<std::complex<float>> destination) {
    std::size_t count = 0;
    while (count < destination.size()) {
        auto sample = ring_.pop();
        if (!sample.has_value()) {
            break;
        }
        destination[count++] = *sample;
    }

    auto result = sdr::devices::core::StreamReadResult {};
    result.samples_read = count;
    result.overflowed = overflowed_;
    if (count > 0U) {
        read_timestamp_ += static_cast<std::uint64_t>(count);
    }
    result.hardware_timestamp = read_timestamp_;
    overflowed_ = false;
    return result;
}

void FakeRadioDevice::FakeRxStream::producer_loop() {
    double phase = 0.0;
    const auto phase_step = 2.0 * std::numbers::pi * kToneOffsetHz / parent_.sample_rate_sps_;

    while (running_.load()) {
        for (std::size_t i = 0; i < kProducerBatch; ++i) {
            const auto sample = std::complex<float>(
                static_cast<float>(std::cos(phase)),
                static_cast<float>(std::sin(phase)));
            if (!ring_.push(sample)) {
                overflowed_ = true;
            } else {
                ++timestamp_;
            }
            phase += phase_step;
            if (phase > 2.0 * std::numbers::pi) {
                phase -= 2.0 * std::numbers::pi;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

std::unique_ptr<sdr::devices::core::IRadioDevice> make_fake_radio_device(const sdr::devices::core::DeviceInfo& info) {
    return std::make_unique<FakeRadioDevice>(info);
}

} // namespace sdr::devices::fake
