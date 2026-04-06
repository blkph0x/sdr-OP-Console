#pragma once

#include "sdr/devices/core/device_info.hpp"
#include "sdr/devices/core/iradio_device.hpp"
#include "sdr/dsp/buffers/lock_free_ring_buffer.hpp"

#include <atomic>
#include <complex>
#include <cstddef>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace sdr::devices::fake {

class FakeRadioDevice final : public sdr::devices::core::IRadioDevice {
public:
    explicit FakeRadioDevice(sdr::devices::core::DeviceInfo info);
    ~FakeRadioDevice() override;

    [[nodiscard]] std::string id() const override;
    [[nodiscard]] sdr::devices::core::DeviceCapability capability() const override;

    void open() override;
    void close() noexcept override;

    void set_center_frequency(double hz) override;
    void set_sample_rate(double samples_per_second) override;
    void set_bandwidth(double hz) override;
    void set_gain(std::string_view stage, double value) override;

    std::unique_ptr<sdr::devices::core::IRxStream> create_rx_stream() override;

private:
    class FakeRxStream final : public sdr::devices::core::IRxStream {
    public:
        explicit FakeRxStream(FakeRadioDevice& parent);
        ~FakeRxStream() override;

        void start() override;
        void stop() noexcept override;
        [[nodiscard]] sdr::devices::core::StreamReadResult read(std::span<std::complex<float>> destination) override;

    private:
        void producer_loop();

        FakeRadioDevice& parent_;
        sdr::dsp::buffers::LockFreeRingBuffer<std::complex<float>> ring_;
        std::atomic<bool> running_ {false};
        std::thread producer_;
        std::uint64_t timestamp_ {0};
        bool overflowed_ {false};
        std::uint64_t read_timestamp_ {0};
    };

    sdr::devices::core::DeviceInfo info_;
    double center_frequency_hz_ {100'000'000.0};
    double sample_rate_sps_ {2'000'000.0};
    double bandwidth_hz_ {1'500'000.0};
    bool opened_ {false};
};

std::unique_ptr<sdr::devices::core::IRadioDevice> make_fake_radio_device(const sdr::devices::core::DeviceInfo& info);

} // namespace sdr::devices::fake
