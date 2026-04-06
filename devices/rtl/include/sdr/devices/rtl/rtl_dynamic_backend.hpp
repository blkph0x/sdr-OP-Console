#pragma once

#include "sdr/devices/core/device_info.hpp"
#include "sdr/devices/core/iradio_device.hpp"
#include "sdr/devices/stub/stub_radio_device.hpp"

#include <algorithm>
#include <complex>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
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

namespace sdr::devices::rtl {

class RtlSdrDynamicApi {
public:
    RtlSdrDynamicApi() = default;
    ~RtlSdrDynamicApi() { unload(); }

    RtlSdrDynamicApi(const RtlSdrDynamicApi&) = delete;
    RtlSdrDynamicApi& operator=(const RtlSdrDynamicApi&) = delete;

    [[nodiscard]] bool load() {
        if (loaded_) return true;

#if defined(_WIN32)
        static constexpr const char* kCandidates[] = {"rtlsdr.dll", "librtlsdr.dll"};
#else
        static constexpr const char* kCandidates[] = {"librtlsdr.so", "librtlsdr.so.0", "librtlsdr.dylib"};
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
        close_ = nullptr;
        open_ = nullptr;
        get_device_count_ = nullptr;
        get_device_name_ = nullptr;
        get_device_usb_strings_ = nullptr;
        set_center_freq_ = nullptr;
        set_sample_rate_ = nullptr;
        set_tuner_gain_mode_ = nullptr;
        set_tuner_gain_ = nullptr;
        set_agc_mode_ = nullptr;
        set_freq_correction_ = nullptr;
        reset_buffer_ = nullptr;
        read_sync_ = nullptr;
#if defined(_WIN32)
        if (handle_ != nullptr) {
            FreeLibrary(static_cast<HMODULE>(handle_));
        }
#else
        if (handle_ != nullptr) {
            dlclose(handle_);
        }
#endif
        handle_ = nullptr;
        loaded_ = false;
        library_name_.clear();
    }

    [[nodiscard]] bool is_loaded() const { return loaded_; }
    [[nodiscard]] std::string library_name() const { return library_name_; }

    [[nodiscard]] std::vector<sdr::devices::core::DeviceInfo> enumerate() const {
        if (!loaded_ || get_device_count_ == nullptr || get_device_name_ == nullptr) return {};
        const auto count = get_device_count_();
        std::vector<sdr::devices::core::DeviceInfo> devices;
        devices.reserve(count);
        for (uint32_t index = 0; index < count; ++index) {
            sdr::devices::core::DeviceInfo info;
            info.backend = "rtl";
            info.id = "rtl-" + std::to_string(index);
            const auto* name = get_device_name_(index);
            info.model = name != nullptr ? name : "RTL-SDR";
            if (get_device_usb_strings_ != nullptr) {
                char manufacturer[256]{};
                char product[256]{};
                char serial[256]{};
                if (get_device_usb_strings_(index, manufacturer, product, serial) == 0) {
                    info.serial = serial;
                    if (product[0] != '\0') info.model = product;
                }
            }
            devices.push_back(std::move(info));
        }
        return devices;
    }

    [[nodiscard]] bool can_stream() const {
        return loaded_ && open_ != nullptr && close_ != nullptr && set_center_freq_ != nullptr &&
               set_sample_rate_ != nullptr && reset_buffer_ != nullptr && read_sync_ != nullptr;
    }

    using device_handle_t = void;

    [[nodiscard]] device_handle_t* open_index(uint32_t index) const {
        if (!can_stream()) return nullptr;
        device_handle_t* device = nullptr;
        if (open_(&device, index) != 0) return nullptr;
        return device;
    }

    void close_device(device_handle_t* device) const {
        if (device != nullptr && close_ != nullptr) {
            close_(device);
        }
    }

    [[nodiscard]] bool configure_device(device_handle_t* device,
                                        double center_frequency_hz,
                                        double sample_rate_sps,
                                        int tuner_gain_tenths_db) const {
        if (device == nullptr || !can_stream()) return false;
        if (set_sample_rate_(device, static_cast<uint32_t>(sample_rate_sps)) != 0) return false;
        if (set_center_freq_(device, static_cast<uint32_t>(center_frequency_hz)) != 0) return false;
        if (set_tuner_gain_mode_ != nullptr) {
            set_tuner_gain_mode_(device, tuner_gain_tenths_db != 0 ? 1 : 0);
        }
        if (tuner_gain_tenths_db != 0 && set_tuner_gain_ != nullptr) {
            set_tuner_gain_(device, tuner_gain_tenths_db);
        }
        if (set_agc_mode_ != nullptr) {
            set_agc_mode_(device, 0);
        }
        if (set_freq_correction_ != nullptr) {
            set_freq_correction_(device, 0);
        }
        return reset_buffer_(device) == 0;
    }

    [[nodiscard]] bool read_sync_bytes(device_handle_t* device,
                                       std::span<unsigned char> destination,
                                       int* out_bytes_read) const {
        if (device == nullptr || read_sync_ == nullptr || destination.empty()) return false;
        return read_sync_(device, destination.data(), static_cast<int>(destination.size()), out_bytes_read) == 0;
    }

private:
    using rtlsdr_get_device_count_fn = uint32_t (*)();
    using rtlsdr_get_device_name_fn = const char* (*)(uint32_t);
    using rtlsdr_get_device_usb_strings_fn = int (*)(uint32_t, char*, char*, char*);
    using rtlsdr_open_fn = int (*)(device_handle_t**, uint32_t);
    using rtlsdr_close_fn = int (*)(device_handle_t*);
    using rtlsdr_set_center_freq_fn = int (*)(device_handle_t*, uint32_t);
    using rtlsdr_set_sample_rate_fn = int (*)(device_handle_t*, uint32_t);
    using rtlsdr_set_tuner_gain_mode_fn = int (*)(device_handle_t*, int);
    using rtlsdr_set_tuner_gain_fn = int (*)(device_handle_t*, int);
    using rtlsdr_set_agc_mode_fn = int (*)(device_handle_t*, int);
    using rtlsdr_set_freq_correction_fn = int (*)(device_handle_t*, int);
    using rtlsdr_reset_buffer_fn = int (*)(device_handle_t*);
    using rtlsdr_read_sync_fn = int (*)(device_handle_t*, void*, int, int*);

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
        get_device_count_ = reinterpret_cast<rtlsdr_get_device_count_fn>(symbol("rtlsdr_get_device_count"));
        get_device_name_ = reinterpret_cast<rtlsdr_get_device_name_fn>(symbol("rtlsdr_get_device_name"));
        get_device_usb_strings_ = reinterpret_cast<rtlsdr_get_device_usb_strings_fn>(symbol("rtlsdr_get_device_usb_strings"));
        open_ = reinterpret_cast<rtlsdr_open_fn>(symbol("rtlsdr_open"));
        close_ = reinterpret_cast<rtlsdr_close_fn>(symbol("rtlsdr_close"));
        set_center_freq_ = reinterpret_cast<rtlsdr_set_center_freq_fn>(symbol("rtlsdr_set_center_freq"));
        set_sample_rate_ = reinterpret_cast<rtlsdr_set_sample_rate_fn>(symbol("rtlsdr_set_sample_rate"));
        set_tuner_gain_mode_ = reinterpret_cast<rtlsdr_set_tuner_gain_mode_fn>(symbol("rtlsdr_set_tuner_gain_mode"));
        set_tuner_gain_ = reinterpret_cast<rtlsdr_set_tuner_gain_fn>(symbol("rtlsdr_set_tuner_gain"));
        set_agc_mode_ = reinterpret_cast<rtlsdr_set_agc_mode_fn>(symbol("rtlsdr_set_agc_mode"));
        set_freq_correction_ = reinterpret_cast<rtlsdr_set_freq_correction_fn>(symbol("rtlsdr_set_freq_correction"));
        reset_buffer_ = reinterpret_cast<rtlsdr_reset_buffer_fn>(symbol("rtlsdr_reset_buffer"));
        read_sync_ = reinterpret_cast<rtlsdr_read_sync_fn>(symbol("rtlsdr_read_sync"));
        if (get_device_count_ == nullptr || get_device_name_ == nullptr) {
            unload();
            return false;
        }
        return true;
    }

    void* handle_ {nullptr};
    bool loaded_ {false};
    std::string library_name_;
    rtlsdr_get_device_count_fn get_device_count_ {nullptr};
    rtlsdr_get_device_name_fn get_device_name_ {nullptr};
    rtlsdr_get_device_usb_strings_fn get_device_usb_strings_ {nullptr};
    rtlsdr_open_fn open_ {nullptr};
    rtlsdr_close_fn close_ {nullptr};
    rtlsdr_set_center_freq_fn set_center_freq_ {nullptr};
    rtlsdr_set_sample_rate_fn set_sample_rate_ {nullptr};
    rtlsdr_set_tuner_gain_mode_fn set_tuner_gain_mode_ {nullptr};
    rtlsdr_set_tuner_gain_fn set_tuner_gain_ {nullptr};
    rtlsdr_set_agc_mode_fn set_agc_mode_ {nullptr};
    rtlsdr_set_freq_correction_fn set_freq_correction_ {nullptr};
    rtlsdr_reset_buffer_fn reset_buffer_ {nullptr};
    rtlsdr_read_sync_fn read_sync_ {nullptr};
};

class RtlRadioDevice final : public sdr::devices::core::IRadioDevice {
public:
    RtlRadioDevice(sdr::devices::core::DeviceInfo info, std::shared_ptr<RtlSdrDynamicApi> api)
        : info_(std::move(info)), api_(std::move(api)) {}
    ~RtlRadioDevice() override { close(); }

    [[nodiscard]] std::string id() const override { return info_.id; }
    [[nodiscard]] sdr::devices::core::DeviceCapability capability() const override {
        return {
            .backend = info_.backend,
            .manufacturer = "RTL-SDR",
            .model = info_.model,
            .serial = info_.serial,
            .rx_supported = true,
            .tx_supported = false,
            .supports_timestamps = false,
            .supported_sample_rates = {900001.0, 1024000.0, 2048000.0, 2400000.0},
            .supported_bandwidths = {0.0},
            .gain_stages = {"tuner", "ppm", "agc"},
            .antenna_ports = {"RX"},
        };
    }

    void open() override {
        if (opened_) return;
        if (!api_ || !api_->load() || !api_->can_stream()) {
            throw std::runtime_error("RTL-SDR runtime library not available for streaming");
        }
        const auto index = parse_device_index(info_.id);
        handle_ = api_->open_index(index);
        if (handle_ == nullptr) {
            throw std::runtime_error("failed to open RTL-SDR device");
        }
        if (!api_->configure_device(handle_, center_frequency_hz_, sample_rate_sps_, tuner_gain_tenths_db_)) {
            api_->close_device(handle_);
            handle_ = nullptr;
            throw std::runtime_error("failed to configure RTL-SDR device");
        }
        opened_ = true;
    }

    void close() noexcept override {
        if (handle_ != nullptr && api_) {
            api_->close_device(handle_);
        }
        handle_ = nullptr;
        opened_ = false;
    }

    void set_center_frequency(double hz) override {
        center_frequency_hz_ = hz;
        if (opened_ && !api_->configure_device(handle_, center_frequency_hz_, sample_rate_sps_, tuner_gain_tenths_db_)) {
            throw std::runtime_error("failed to apply RTL center frequency");
        }
    }
    void set_sample_rate(double samples_per_second) override {
        sample_rate_sps_ = samples_per_second;
        if (opened_ && !api_->configure_device(handle_, center_frequency_hz_, sample_rate_sps_, tuner_gain_tenths_db_)) {
            throw std::runtime_error("failed to apply RTL center frequency");
        }
    }
    void set_bandwidth(double hz) override { bandwidth_hz_ = hz; }
    void set_gain(std::string_view stage, double value) override {
        if (stage == "tuner") {
            tuner_gain_tenths_db_ = static_cast<int>(value * 10.0);
            if (opened_) {
                if (!api_->configure_device(handle_, center_frequency_hz_, sample_rate_sps_, tuner_gain_tenths_db_)) {
                    throw std::runtime_error("failed to apply RTL tuner gain");
                }
            }
        } else if (stage == "ppm") {
            ppm_correction_ = static_cast<int>(value);
            if (opened_) {
                if (!api_->configure_device(handle_, center_frequency_hz_, sample_rate_sps_, tuner_gain_tenths_db_)) {
                    throw std::runtime_error("failed to apply RTL PPM correction");
                }
            }
        } else if (stage == "agc") {
            agc_enabled_ = value != 0.0;
            if (opened_) {
                if (!api_->configure_device(handle_, center_frequency_hz_, sample_rate_sps_, tuner_gain_tenths_db_)) {
                    throw std::runtime_error("failed to apply RTL AGC state");
                }
            }
        }
    }

    std::unique_ptr<sdr::devices::core::IRxStream> create_rx_stream() override {
        if (!opened_) throw std::runtime_error("device must be opened before creating a stream");
        return std::make_unique<RtlRxStream>(*this);
    }

private:
    class RtlRxStream final : public sdr::devices::core::IRxStream {
    public:
        explicit RtlRxStream(RtlRadioDevice& parent) : parent_(parent) {}
        void start() override { running_ = true; }
        void stop() noexcept override { running_ = false; }
        [[nodiscard]] sdr::devices::core::StreamReadResult read(std::span<std::complex<float>> destination) override {
            if (!running_) return {};
            std::vector<unsigned char> raw(destination.size() * 2U);
            std::size_t total_bytes_read = 0;
            for (int attempt = 0; attempt < 4 && total_bytes_read < raw.size(); ++attempt) {
                int bytes_read = 0;
                auto chunk = std::span<unsigned char>(raw.data() + total_bytes_read, raw.size() - total_bytes_read);
                if (!parent_.api_->read_sync_bytes(parent_.handle_, chunk, &bytes_read) || bytes_read <= 0) {
                    break;
                }
                total_bytes_read += static_cast<std::size_t>(bytes_read);
            }
            if (total_bytes_read < 2) {
                return {};
            }
            const auto sample_count = std::min(destination.size(), total_bytes_read / 2U);
            for (std::size_t i = 0; i < sample_count; ++i) {
                const auto i_sample = (static_cast<float>(raw[2U * i]) - 127.5f) / 127.5f;
                const auto q_sample = (static_cast<float>(raw[2U * i + 1U]) - 127.5f) / 127.5f;
                destination[i] = {i_sample, q_sample};
            }
            sample_cursor_ += sample_count;
            return {
                .samples_read = sample_count,
                .overflowed = false,
                .hardware_timestamp = sample_cursor_,
            };
        }
    private:
        RtlRadioDevice& parent_;
        bool running_ {false};
        std::uint64_t sample_cursor_ {0};
    };

    static uint32_t parse_device_index(std::string_view id) {
        const auto pos = id.rfind('-');
        if (pos == std::string_view::npos) return 0;
        return static_cast<uint32_t>(std::stoul(std::string(id.substr(pos + 1))));
    }

    sdr::devices::core::DeviceInfo info_;
    std::shared_ptr<RtlSdrDynamicApi> api_;
    typename RtlSdrDynamicApi::device_handle_t* handle_ {nullptr};
    bool opened_ {false};
    double center_frequency_hz_ {100'000'000.0};
    double sample_rate_sps_ {2'048'000.0};
    double bandwidth_hz_ {0.0};
    int tuner_gain_tenths_db_ {0};
    int ppm_correction_ {0};
    bool agc_enabled_ {false};
};

class RtlBackend {
public:
    RtlBackend() : api_(std::make_shared<RtlSdrDynamicApi>()) {}

    [[nodiscard]] bool available() { return api_->load(); }
    [[nodiscard]] std::vector<sdr::devices::core::DeviceInfo> discover_devices() {
        if (!api_->load()) return {};
        return api_->enumerate();
    }
    [[nodiscard]] std::unique_ptr<sdr::devices::core::IRadioDevice> create_device(const sdr::devices::core::DeviceInfo& info) const {
        if (api_->load() && api_->can_stream()) {
            return std::make_unique<RtlRadioDevice>(info, api_);
        }
        return sdr::devices::stub::make_rtl_radio_device(info);
    }
    [[nodiscard]] std::string loaded_library_name() const { return api_->library_name(); }
    [[nodiscard]] bool can_stream() const { return api_->can_stream(); }
private:
    std::shared_ptr<RtlSdrDynamicApi> api_;
};

inline std::unique_ptr<sdr::devices::core::IRadioDevice> make_rtl_radio_device(const sdr::devices::core::DeviceInfo& info) {
    RtlBackend backend;
    return backend.create_device(info);
}

} // namespace sdr::devices::rtl
