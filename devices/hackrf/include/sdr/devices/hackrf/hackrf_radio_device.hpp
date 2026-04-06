#pragma once

#include "sdr/devices/core/device_info.hpp"
#include "sdr/devices/core/iradio_device.hpp"

#include <algorithm>
#include <complex>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace sdr::devices::hackrf {

class HackrfDynamicApi {
public:
    struct DeviceHandle;
    struct Transfer {
        DeviceHandle* device;
        unsigned char* buffer;
        int valid_length;
        void* rx_ctx;
        void* tx_ctx;
    };
    using RxCallback = int (*)(Transfer* transfer);

    ~HackrfDynamicApi() { unload(); }
    HackrfDynamicApi() = default;
    HackrfDynamicApi(const HackrfDynamicApi&) = delete;
    HackrfDynamicApi& operator=(const HackrfDynamicApi&) = delete;

    [[nodiscard]] bool load() {
        if (loaded_) return true;
#if defined(_WIN32)
        static constexpr const char* kCandidates[] = {"hackrf.dll", "libhackrf.dll"};
#else
        static constexpr const char* kCandidates[] = {"libhackrf.so", "libhackrf.so.0", "libhackrf.dylib"};
#endif
        for (const auto* candidate : kCandidates) {
            if (try_load(candidate)) {
                if (init_ != nullptr && init_() != 0) {
                    unload();
                    return false;
                }
                library_name_ = candidate;
                loaded_ = true;
                return true;
            }
        }
        unload();
        return false;
    }

    void unload() {
        if (loaded_ && exit_ != nullptr) exit_();
        init_ = nullptr;
        exit_ = nullptr;
        open_ = nullptr;
        close_ = nullptr;
        set_sample_rate_ = nullptr;
        set_freq_ = nullptr;
        set_lna_gain_ = nullptr;
        set_vga_gain_ = nullptr;
        set_amp_enable_ = nullptr;
        start_rx_ = nullptr;
        stop_rx_ = nullptr;
        is_streaming_ = nullptr;
#if defined(_WIN32)
        if (handle_ != nullptr) FreeLibrary(static_cast<HMODULE>(handle_));
#else
        if (handle_ != nullptr) dlclose(handle_);
#endif
        handle_ = nullptr;
        loaded_ = false;
        library_name_.clear();
    }

    [[nodiscard]] bool can_stream() const {
        return loaded_ && open_ != nullptr && close_ != nullptr && set_sample_rate_ != nullptr &&
               set_freq_ != nullptr && start_rx_ != nullptr && stop_rx_ != nullptr;
    }

    [[nodiscard]] DeviceHandle* open_default() const {
        if (!can_stream()) return nullptr;
        DeviceHandle* device = nullptr;
        return open_(&device) == 0 ? device : nullptr;
    }

    void close_device(DeviceHandle* device) const {
        if (device != nullptr && close_ != nullptr) close_(device);
    }

    [[nodiscard]] bool configure(DeviceHandle* device, double center_frequency_hz, double sample_rate_sps) const {
        if (device == nullptr || !can_stream()) return false;
        if (set_sample_rate_(device, sample_rate_sps) != 0) return false;
        return set_freq_(device, static_cast<uint64_t>(center_frequency_hz)) == 0;
    }

    [[nodiscard]] bool start_rx(DeviceHandle* device, RxCallback callback, void* context) const {
        return device != nullptr && start_rx_ != nullptr && start_rx_(device, callback, context) == 0;
    }
    void stop_rx(DeviceHandle* device) const { if (device != nullptr && stop_rx_ != nullptr) stop_rx_(device); }
    [[nodiscard]] bool is_streaming(DeviceHandle* device) const { return device != nullptr && is_streaming_ != nullptr ? is_streaming_(device) != 0 : false; }

private:
    using hackrf_init_fn = int (*)();
    using hackrf_exit_fn = int (*)();
    using hackrf_open_fn = int (*)(DeviceHandle**);
    using hackrf_close_fn = int (*)(DeviceHandle*);
    using hackrf_set_sample_rate_fn = int (*)(DeviceHandle*, double);
    using hackrf_set_freq_fn = int (*)(DeviceHandle*, uint64_t);
    using hackrf_set_lna_gain_fn = int (*)(DeviceHandle*, uint32_t);
    using hackrf_set_vga_gain_fn = int (*)(DeviceHandle*, uint32_t);
    using hackrf_set_amp_enable_fn = int (*)(DeviceHandle*, uint8_t);
    using hackrf_start_rx_fn = int (*)(DeviceHandle*, RxCallback, void*);
    using hackrf_stop_rx_fn = int (*)(DeviceHandle*);
    using hackrf_is_streaming_fn = int (*)(DeviceHandle*);

    [[nodiscard]] bool try_load(const char* library_name) {
#if defined(_WIN32)
        handle_ = LoadLibraryA(library_name);
        if (handle_ == nullptr) return false;
        auto symbol = [this](const char* name) { return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(handle_), name)); };
#else
        handle_ = dlopen(library_name, RTLD_LAZY);
        if (handle_ == nullptr) return false;
        auto symbol = [this](const char* name) { return dlsym(handle_, name); };
#endif
        init_ = reinterpret_cast<hackrf_init_fn>(symbol("hackrf_init"));
        exit_ = reinterpret_cast<hackrf_exit_fn>(symbol("hackrf_exit"));
        open_ = reinterpret_cast<hackrf_open_fn>(symbol("hackrf_open"));
        close_ = reinterpret_cast<hackrf_close_fn>(symbol("hackrf_close"));
        set_sample_rate_ = reinterpret_cast<hackrf_set_sample_rate_fn>(symbol("hackrf_set_sample_rate"));
        set_freq_ = reinterpret_cast<hackrf_set_freq_fn>(symbol("hackrf_set_freq"));
        set_lna_gain_ = reinterpret_cast<hackrf_set_lna_gain_fn>(symbol("hackrf_set_lna_gain"));
        set_vga_gain_ = reinterpret_cast<hackrf_set_vga_gain_fn>(symbol("hackrf_set_vga_gain"));
        set_amp_enable_ = reinterpret_cast<hackrf_set_amp_enable_fn>(symbol("hackrf_set_amp_enable"));
        start_rx_ = reinterpret_cast<hackrf_start_rx_fn>(symbol("hackrf_start_rx"));
        stop_rx_ = reinterpret_cast<hackrf_stop_rx_fn>(symbol("hackrf_stop_rx"));
        is_streaming_ = reinterpret_cast<hackrf_is_streaming_fn>(symbol("hackrf_is_streaming"));
        if (init_ == nullptr || exit_ == nullptr || open_ == nullptr || close_ == nullptr) {
            unload();
            return false;
        }
        return true;
    }

    void* handle_ {nullptr};
    bool loaded_ {false};
    std::string library_name_;
    hackrf_init_fn init_ {nullptr};
    hackrf_exit_fn exit_ {nullptr};
    hackrf_open_fn open_ {nullptr};
    hackrf_close_fn close_ {nullptr};
    hackrf_set_sample_rate_fn set_sample_rate_ {nullptr};
    hackrf_set_freq_fn set_freq_ {nullptr};
    hackrf_set_lna_gain_fn set_lna_gain_ {nullptr};
    hackrf_set_vga_gain_fn set_vga_gain_ {nullptr};
    hackrf_set_amp_enable_fn set_amp_enable_ {nullptr};
    hackrf_start_rx_fn start_rx_ {nullptr};
    hackrf_stop_rx_fn stop_rx_ {nullptr};
    hackrf_is_streaming_fn is_streaming_ {nullptr};
};

class HackrfRadioDevice final : public sdr::devices::core::IRadioDevice {
public:
    explicit HackrfRadioDevice(sdr::devices::core::DeviceInfo info) : info_(std::move(info)) {}
    ~HackrfRadioDevice() override { close(); }

    [[nodiscard]] std::string id() const override { return info_.id; }
    [[nodiscard]] sdr::devices::core::DeviceCapability capability() const override {
        return {
            .backend = info_.backend,
            .manufacturer = "Great Scott Gadgets",
            .model = info_.model,
            .serial = info_.serial,
            .rx_supported = true,
            .tx_supported = true,
            .supports_timestamps = false,
            .supported_sample_rates = {2'000'000.0, 5'000'000.0, 10'000'000.0, 20'000'000.0},
            .supported_bandwidths = {1'750'000.0, 2'500'000.0, 5'000'000.0, 10'000'000.0},
            .gain_stages = {"LNA", "VGA", "AMP"},
            .antenna_ports = {"RX", "TX"},
        };
    }

    void open() override {
        if (opened_) return;
        if (!api_.load() || !api_.can_stream()) throw std::runtime_error("HackRF runtime unavailable");
        device_ = api_.open_default();
        if (device_ == nullptr) throw std::runtime_error("failed to open HackRF device");
        if (!api_.configure(device_, center_frequency_hz_, sample_rate_sps_)) {
            api_.close_device(device_);
            device_ = nullptr;
            throw std::runtime_error("failed to configure HackRF device");
        }
        opened_ = true;
    }

    void close() noexcept override {
        opened_ = false;
        if (device_ != nullptr) {
            api_.close_device(device_);
            device_ = nullptr;
        }
        api_.unload();
    }

    void set_center_frequency(double hz) override {
        center_frequency_hz_ = hz;
        if (opened_ && !api_.configure(device_, center_frequency_hz_, sample_rate_sps_)) throw std::runtime_error("failed to apply HackRF center frequency");
    }
    void set_sample_rate(double samples_per_second) override {
        sample_rate_sps_ = samples_per_second;
        if (opened_ && !api_.configure(device_, center_frequency_hz_, sample_rate_sps_)) throw std::runtime_error("failed to apply HackRF sample rate");
    }
    void set_bandwidth(double hz) override { bandwidth_hz_ = hz; }
    void set_gain(std::string_view, double) override {}

    std::unique_ptr<sdr::devices::core::IRxStream> create_rx_stream() override {
        if (!opened_ || device_ == nullptr) throw std::runtime_error("HackRF device must be open before creating RX stream");
        return std::make_unique<HackrfRxStream>(*this);
    }

private:
    class HackrfRxStream final : public sdr::devices::core::IRxStream {
    public:
        explicit HackrfRxStream(HackrfRadioDevice& parent) : parent_(parent) {}
        ~HackrfRxStream() override { stop(); }

        void start() override {
            if (started_) return;
            queue_.clear();
            dropped_samples_ = 0;
            timestamp_ = 0;
            if (!parent_.api_.start_rx(parent_.device_, &HackrfRxStream::rx_callback, this)) {
                throw std::runtime_error("failed to start HackRF RX stream");
            }
            started_ = true;
        }

        void stop() noexcept override {
            if (!started_) return;
            parent_.api_.stop_rx(parent_.device_);
            {
                std::scoped_lock lock(mutex_);
                queue_.clear();
            }
            started_ = false;
        }

        [[nodiscard]] sdr::devices::core::StreamReadResult read(std::span<std::complex<float>> destination) override {
            sdr::devices::core::StreamReadResult result;
            if (!started_ || destination.empty()) return result;
            std::unique_lock lock(mutex_);
            cv_.wait_for(lock, std::chrono::milliseconds(100), [this] { return !queue_.empty() || !started_; });
            if (queue_.empty()) return result;
            auto& front = queue_.front();
            const auto count = std::min(front.size(), destination.size());
            std::copy_n(front.begin(), static_cast<std::ptrdiff_t>(count), destination.begin());
            if (count == front.size()) queue_.pop_front();
            else front.erase(front.begin(), front.begin() + static_cast<std::ptrdiff_t>(count));
            result.samples_read = count;
            result.overflowed = dropped_samples_ != 0;
            timestamp_ += static_cast<uint64_t>(count);
            result.hardware_timestamp = timestamp_;
            return result;
        }

    private:
        static int rx_callback(HackrfDynamicApi::Transfer* transfer) {
            if (transfer == nullptr || transfer->rx_ctx == nullptr || transfer->buffer == nullptr || transfer->valid_length <= 1) return 0;
            auto* self = static_cast<HackrfRxStream*>(transfer->rx_ctx);
            std::vector<std::complex<float>> batch;
            batch.reserve(static_cast<size_t>(transfer->valid_length / 2));
            for (int i = 0; i + 1 < transfer->valid_length; i += 2) {
                const auto i_sample = (static_cast<int>(transfer->buffer[i]) - 128) / 128.0f;
                const auto q_sample = (static_cast<int>(transfer->buffer[i + 1]) - 128) / 128.0f;
                batch.emplace_back(i_sample, q_sample);
            }
            {
                std::scoped_lock lock(self->mutex_);
                if (self->queue_.size() >= kMaxQueuedBatches) {
                    self->dropped_samples_ += batch.size();
                    self->queue_.pop_front();
                }
                self->queue_.push_back(std::move(batch));
            }
            self->cv_.notify_one();
            return 0;
        }

        static constexpr size_t kMaxQueuedBatches = 8;
        HackrfRadioDevice& parent_;
        bool started_ {false};
        std::mutex mutex_;
        std::condition_variable cv_;
        std::deque<std::vector<std::complex<float>>> queue_;
        size_t dropped_samples_ {0};
        uint64_t timestamp_ {0};
    };

    sdr::devices::core::DeviceInfo info_;
    HackrfDynamicApi api_;
    HackrfDynamicApi::DeviceHandle* device_ {nullptr};
    bool opened_ {false};
    double center_frequency_hz_ {100'000'000.0};
    double sample_rate_sps_ {10'000'000.0};
    double bandwidth_hz_ {10'000'000.0};
};

inline std::unique_ptr<sdr::devices::core::IRadioDevice> make_hackrf_radio_device(const sdr::devices::core::DeviceInfo& info) {
    return std::make_unique<HackrfRadioDevice>(info);
}

} // namespace sdr::devices::hackrf
