#pragma once

#include "sdr/devices/core/device_info.hpp"
#include "sdr/devices/core/iradio_device.hpp"

#include <complex>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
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

namespace sdr::devices::soapy {

class SoapyLiveApi {
public:
    SoapyLiveApi() = default;
    ~SoapyLiveApi() { unload(); }

    SoapyLiveApi(const SoapyLiveApi&) = delete;
    SoapyLiveApi& operator=(const SoapyLiveApi&) = delete;

    bool load() {
        if (loaded_) return true;
#if defined(_WIN32)
        static constexpr const char* kCandidates[] = {"SoapySDR.dll", "soapysdr.dll"};
#else
        static constexpr const char* kCandidates[] = {"libSoapySDR.so", "libSoapySDR.so.0.8", "libSoapySDR.dylib"};
#endif
        for (const auto* candidate : kCandidates) {
            if (try_load(candidate)) {
                loaded_ = true;
                library_name_ = candidate;
                return true;
            }
        }
        unload();
        return false;
    }

    void unload() {
        device_make_ = nullptr;
        device_unmake_ = nullptr;
        device_set_frequency_ = nullptr;
        device_set_sample_rate_ = nullptr;
        device_set_bandwidth_ = nullptr;
        device_setup_stream_ = nullptr;
        device_close_stream_ = nullptr;
        device_activate_stream_ = nullptr;
        device_deactivate_stream_ = nullptr;
        device_read_stream_ = nullptr;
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
        return loaded_ && device_make_ != nullptr && device_unmake_ != nullptr &&
               device_set_frequency_ != nullptr && device_set_sample_rate_ != nullptr &&
               device_setup_stream_ != nullptr && device_activate_stream_ != nullptr &&
               device_deactivate_stream_ != nullptr && device_read_stream_ != nullptr;
    }

    [[nodiscard]] std::string library_name() const { return library_name_; }

    using DeviceHandle = void;
    using StreamHandle = void;

    [[nodiscard]] DeviceHandle* make_device(const char* args = nullptr) const {
        return can_stream() ? device_make_(args) : nullptr;
    }

    void unmake_device(DeviceHandle* device) const {
        if (device != nullptr && device_unmake_ != nullptr) device_unmake_(device);
    }

    bool configure(DeviceHandle* device, double center_hz, double rate_sps, double bandwidth_hz) const {
        if (device == nullptr || !can_stream()) return false;
        if (device_set_sample_rate_(device, 0, 0, rate_sps) != 0) return false;
        if (device_set_frequency_(device, 0, 0, center_hz, nullptr) != 0) return false;
        if (device_set_bandwidth_ != nullptr && bandwidth_hz > 0.0) {
            if (device_set_bandwidth_(device, 0, 0, bandwidth_hz) != 0) return false;
        }
        return true;
    }

    [[nodiscard]] StreamHandle* create_rx_stream(DeviceHandle* device) const {
        if (device == nullptr || device_setup_stream_ == nullptr) return nullptr;
        return device_setup_stream_(device, 0, "CF32", nullptr, 0, nullptr);
    }

    bool activate(StreamHandle* stream) const {
        return stream != nullptr && device_activate_stream_ != nullptr &&
               device_activate_stream_(stream, 0, 0, 0) == 0;
    }

    void deactivate(StreamHandle* stream) const {
        if (stream != nullptr && device_deactivate_stream_ != nullptr) {
            device_deactivate_stream_(stream, 0, 0);
        }
    }

    void close_stream(DeviceHandle* device, StreamHandle* stream) const {
        if (device != nullptr && stream != nullptr && device_close_stream_ != nullptr) {
            device_close_stream_(device, stream);
        }
    }

    std::size_t read_cf32(StreamHandle* stream, std::span<std::complex<float>> output, long timeout_us) const {
        if (stream == nullptr || output.empty() || device_read_stream_ == nullptr) return 0;
        void* buffers[1] { output.data() };
        int flags = 0;
        long long time_ns = 0;
        const auto count = device_read_stream_(stream, buffers, output.size(), &flags, &time_ns, timeout_us);
        return count > 0 ? static_cast<std::size_t>(count) : 0U;
    }

private:
    using device_make_fn = DeviceHandle* (*)(const char*);
    using device_unmake_fn = void (*)(DeviceHandle*);
    using device_set_frequency_fn = int (*)(DeviceHandle*, int, std::size_t, double, const char*);
    using device_set_sample_rate_fn = int (*)(DeviceHandle*, int, std::size_t, double);
    using device_set_bandwidth_fn = int (*)(DeviceHandle*, int, std::size_t, double);
    using device_setup_stream_fn = StreamHandle* (*)(DeviceHandle*, int, const char*, const std::size_t*, std::size_t, const char*);
    using device_close_stream_fn = void (*)(DeviceHandle*, StreamHandle*);
    using device_activate_stream_fn = int (*)(StreamHandle*, int, long long, std::size_t);
    using device_deactivate_stream_fn = int (*)(StreamHandle*, int, long long);
    using device_read_stream_fn = int (*)(StreamHandle*, void* const*, std::size_t, int*, long long*, long);

    bool try_load(const char* library_name) {
#if defined(_WIN32)
        handle_ = LoadLibraryA(library_name);
        if (handle_ == nullptr) return false;
        auto symbol = [this](const char* name) { return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(handle_), name)); };
#else
        handle_ = dlopen(library_name, RTLD_LAZY);
        if (handle_ == nullptr) return false;
        auto symbol = [this](const char* name) { return dlsym(handle_, name); };
#endif
        device_make_ = reinterpret_cast<device_make_fn>(symbol("SoapySDRDevice_make"));
        device_unmake_ = reinterpret_cast<device_unmake_fn>(symbol("SoapySDRDevice_unmake"));
        device_set_frequency_ = reinterpret_cast<device_set_frequency_fn>(symbol("SoapySDRDevice_setFrequency"));
        device_set_sample_rate_ = reinterpret_cast<device_set_sample_rate_fn>(symbol("SoapySDRDevice_setSampleRate"));
        device_set_bandwidth_ = reinterpret_cast<device_set_bandwidth_fn>(symbol("SoapySDRDevice_setBandwidth"));
        device_setup_stream_ = reinterpret_cast<device_setup_stream_fn>(symbol("SoapySDRDevice_setupStream"));
        device_close_stream_ = reinterpret_cast<device_close_stream_fn>(symbol("SoapySDRDevice_closeStream"));
        device_activate_stream_ = reinterpret_cast<device_activate_stream_fn>(symbol("SoapySDRDevice_activateStream"));
        device_deactivate_stream_ = reinterpret_cast<device_deactivate_stream_fn>(symbol("SoapySDRDevice_deactivateStream"));
        device_read_stream_ = reinterpret_cast<device_read_stream_fn>(symbol("SoapySDRDevice_readStream"));
        return can_stream();
    }

    void* handle_ {nullptr};
    bool loaded_ {false};
    std::string library_name_;
    device_make_fn device_make_ {nullptr};
    device_unmake_fn device_unmake_ {nullptr};
    device_set_frequency_fn device_set_frequency_ {nullptr};
    device_set_sample_rate_fn device_set_sample_rate_ {nullptr};
    device_set_bandwidth_fn device_set_bandwidth_ {nullptr};
    device_setup_stream_fn device_setup_stream_ {nullptr};
    device_close_stream_fn device_close_stream_ {nullptr};
    device_activate_stream_fn device_activate_stream_ {nullptr};
    device_deactivate_stream_fn device_deactivate_stream_ {nullptr};
    device_read_stream_fn device_read_stream_ {nullptr};
};

} // namespace sdr::devices::soapy
