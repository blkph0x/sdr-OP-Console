#pragma once

#include "sdr/devices/core/device_info.hpp"
#include "sdr/devices/core/iradio_device.hpp"

#include <algorithm>
#include <complex>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace sdr::devices::airspy {

class AirspyDynamicApi {
public:
    struct DeviceHandle;
    struct Transfer {
        DeviceHandle* device;
        void* context;
        const void* samples;
        int sample_count;
        uint64_t dropped_samples;
    };
    using RxCallback = int (*)(Transfer* transfer);

    ~AirspyDynamicApi() { unload(); }
    AirspyDynamicApi(const AirspyDynamicApi&) = delete;
    AirspyDynamicApi& operator=(const AirspyDynamicApi&) = delete;
    AirspyDynamicApi() = default;

    [[nodiscard]] bool load() {
        if (loaded_) return true;
#if defined(_WIN32)
        static constexpr const char* kCandidates[] = {"airspy.dll", "libairspy.dll"};
#else
        static constexpr const char* kCandidates[] = {"libairspy.so", "libairspy.so.0", "libairspy.dylib"};
#endif
        for (const auto* candidate : kCandidates) {
            if (try_load(candidate)) {
                library_name_ = candidate;
                loaded_ = true;
                return true;
            }
        }
        unload();
        return false;
    }

    void unload() {
        open_ = nullptr;
        close_ = nullptr;
        set_samplerate_ = nullptr;
        set_freq_ = nullptr;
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

    [[nodiscard]] bool available() const { return loaded_; }
    [[nodiscard]] bool can_stream() const {
        return loaded_ && open_ != nullptr && close_ != nullptr && set_samplerate_ != nullptr &&
               set_freq_ != nullptr && start_rx_ != nullptr && stop_rx_ != nullptr;
    }

    [[nodiscard]] std::string library_name() const { return library_name_; }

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
        if (set_samplerate_(device, static_cast<uint32_t>(sample_rate_sps)) != 0) return false;
        return set_freq_(device, static_cast<uint32_t>(center_frequency_hz)) == 0;
    }

    [[nodiscard]] bool start_rx(DeviceHandle* device, RxCallback callback, void* context) const {
        return device != nullptr && start_rx_ != nullptr && start_rx_(device, callback, context) == 0;
    }

    void stop_rx(DeviceHandle* device) const {
        if (device != nullptr && stop_rx_ != nullptr) stop_rx_(device);
    }

    [[nodiscard]] bool is_streaming(DeviceHandle* device) const {
        return device != nullptr && is_streaming_ != nullptr ? is_streaming_(device) != 0 : false;
    }

private:
    using airspy_open_fn = int (*)(DeviceHandle**);
    using airspy_close_fn = int (*)(DeviceHandle*);
    using airspy_set_samplerate_fn = int (*)(DeviceHandle*, uint32_t);
    using airspy_set_freq_fn = int (*)(DeviceHandle*, uint32_t);
    using airspy_start_rx_fn = int (*)(DeviceHandle*, RxCallback, void*);
    using airspy_stop_rx_fn = int (*)(DeviceHandle*);
    using airspy_is_streaming_fn = int (*)(DeviceHandle*);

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
        open_ = reinterpret_cast<airspy_open_fn>(symbol("airspy_open"));
        close_ = reinterpret_cast<airspy_close_fn>(symbol("airspy_close"));
        set_samplerate_ = reinterpret_cast<airspy_set_samplerate_fn>(symbol("airspy_set_samplerate"));
        set_freq_ = reinterpret_cast<airspy_set_freq_fn>(symbol("airspy_set_freq"));
        start_rx_ = reinterpret_cast<airspy_start_rx_fn>(symbol("airspy_start_rx"));
        stop_rx_ = reinterpret_cast<airspy_stop_rx_fn>(symbol("airspy_stop_rx"));
        is_streaming_ = reinterpret_cast<airspy_is_streaming_fn>(symbol("airspy_is_streaming"));
        if (open_ == nullptr || close_ == nullptr) {
            unload();
            return false;
        }
        return true;
    }

    void* handle_ {nullptr};
    bool loaded_ {false};
    std::string library_name_;
    airspy_open_fn open_ {nullptr};
    airspy_close_fn close_ {nullptr};
    airspy_set_samplerate_fn set_samplerate_ {nullptr};
    airspy_set_freq_fn set_freq_ {nullptr};
    airspy_start_rx_fn start_rx_ {nullptr};
    airspy_stop_rx_fn stop_rx_ {nullptr};
    airspy_is_streaming_fn is_streaming_ {nullptr};
};

class AirspyRadioDevice final : public sdr::devices::core::IRadioDevice {
public:
    explicit AirspyRadioDevice(sdr::devices::core::DeviceInfo info) : info_(std::move(info)) {}
    ~AirspyRadioDevice() override { close(); }

    [[nodiscard]] std::string id() const override { return info_.id; }

    [[nodiscard]] sdr::devices::core::DeviceCapability capability() const override {
        return {
            .backend = info_.backend,
            .manufacturer = "Airspy",
            .model = info_.model,
            .serial = info_.serial,
            .rx_supported = true,
            .tx_supported = false,
            .supports_timestamps = false,
            .supported_sample_rates = {2'500'000.0, 3'000'000.0, 6'000'000.0, 10'000'000.0},
            .supported_bandwidths = {2'500'000.0, 6'000'000.0, 10'000'000.0},
            .gain_stages = {"LNA", "MIX", "VGA"},
            .antenna_ports = {"RX"},
        };
    }

    void open() override {
        if (opened_) return;
        if (!api_.load() || !api_.can_stream()) throw std::runtime_error("Airspy runtime unavailable");
        device_ = api_.open_default();
        if (device_ == nullptr) throw std::runtime_error("failed to open Airspy device");
        if (!api_.configure(device_, center_frequency_hz_, sample_rate_sps_)) {
            api_.close_device(device_);
            device_ = nullptr;
            throw std::runtime_error("failed to configure Airspy device");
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
        if (opened_ && !api_.configure(device_, center_frequency_hz_, sample_rate_sps_)) {
            throw std::runtime_error("failed to apply Airspy center frequency");
        }
    }

    void set_sample_rate(double samples_per_second) override {
        sample_rate_sps_ = samples_per_second;
        if (opened_ && !api_.configure(device_, center_frequency_hz_, sample_rate_sps_)) {
            throw std::runtime_error("failed to apply Airspy sample rate");
        }
    }

    void set_bandwidth(double hz) override { bandwidth_hz_ = hz; }
    void set_gain(std::string_view, double) override {}

    std::unique_ptr<sdr::devices::core::IRxStream> create_rx_stream() override {
        if (!opened_ || device_ == nullptr) throw std::runtime_error("Airspy device must be open before creating RX stream");
        return std::make_unique<AirspyRxStream>(*this);
    }

private:
    class AirspyRxStream final : public sdr::devices::core::IRxStream {
    public:
        explicit AirspyRxStream(AirspyRadioDevice& parent) : parent_(parent) {}
        ~AirspyRxStream() override { stop(); }

        void start() override {
            if (started_) return;
            queue_.clear();
            dropped_samples_ = 0;
            timestamp_ = 0;
            if (!parent_.api_.start_rx(parent_.device_, &AirspyRxStream::rx_callback, this)) {
                throw std::runtime_error("failed to start Airspy RX stream");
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
            if (count == front.size()) {
                queue_.pop_front();
            } else {
                front.erase(front.begin(), front.begin() + static_cast<std::ptrdiff_t>(count));
            }
            result.samples_read = count;
            result.overflowed = dropped_samples_ != 0;
            timestamp_ += static_cast<uint64_t>(count);
            result.hardware_timestamp = timestamp_;
            return result;
        }

    private:
        static int rx_callback(AirspyDynamicApi::Transfer* transfer) {
            if (transfer == nullptr || transfer->context == nullptr || transfer->samples == nullptr || transfer->sample_count <= 0) return 0;
            auto* self = static_cast<AirspyRxStream*>(transfer->context);
            const auto* raw = static_cast<const float*>(transfer->samples);
            std::vector<std::complex<float>> batch;
            batch.reserve(static_cast<size_t>(transfer->sample_count));
            for (int i = 0; i < transfer->sample_count; ++i) {
                const auto index = static_cast<size_t>(i) * 2U;
                batch.emplace_back(raw[index], raw[index + 1U]);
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
        AirspyRadioDevice& parent_;
        bool started_ {false};
        std::mutex mutex_;
        std::condition_variable cv_;
        std::deque<std::vector<std::complex<float>>> queue_;
        size_t dropped_samples_ {0};
        uint64_t timestamp_ {0};
    };

    sdr::devices::core::DeviceInfo info_;
    AirspyDynamicApi api_;
    AirspyDynamicApi::DeviceHandle* device_ {nullptr};
    bool opened_ {false};
    double center_frequency_hz_ {100'000'000.0};
    double sample_rate_sps_ {10'000'000.0};
    double bandwidth_hz_ {10'000'000.0};
};

inline std::unique_ptr<sdr::devices::core::IRadioDevice> make_airspy_radio_device(const sdr::devices::core::DeviceInfo& info) {
    return std::make_unique<AirspyRadioDevice>(info);
}

} // namespace sdr::devices::airspy
