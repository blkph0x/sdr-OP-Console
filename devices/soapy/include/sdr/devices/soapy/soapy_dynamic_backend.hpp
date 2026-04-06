#pragma once

#include "sdr/devices/core/device_info.hpp"
#include "sdr/devices/core/iradio_device.hpp"
#include "sdr/devices/stub/stub_radio_device.hpp"

#include <cstddef>
#include <memory>
#include <string>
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

class SoapyBackend {
public:
    SoapyBackend() = default;
    ~SoapyBackend() { unload(); }

    SoapyBackend(const SoapyBackend&) = delete;
    SoapyBackend& operator=(const SoapyBackend&) = delete;

    [[nodiscard]] bool available() const noexcept { return handle_ != nullptr && enumerate_ != nullptr; }

    bool probe() {
        unload();
#if defined(_WIN32)
        for (const auto* candidate : {"SoapySDR.dll", "soapysdr.dll"}) {
            handle_ = LoadLibraryA(candidate);
            if (handle_ != nullptr) break;
        }
        if (handle_ != nullptr) {
            enumerate_ = reinterpret_cast<SoapySDRKwargsListEnumerateFn>(GetProcAddress(static_cast<HMODULE>(handle_), "SoapySDRDevice_enumerate"));
            kwargs_list_clear_ = reinterpret_cast<SoapySDRKwargsListClearFn>(GetProcAddress(static_cast<HMODULE>(handle_), "SoapySDRKwargsList_clear"));
        }
#else
        for (const auto* candidate : {"libSoapySDR.so", "libSoapySDR.so.0.8", "libSoapySDR.dylib"}) {
            handle_ = dlopen(candidate, RTLD_LAZY);
            if (handle_ != nullptr) break;
        }
        if (handle_ != nullptr) {
            enumerate_ = reinterpret_cast<SoapySDRKwargsListEnumerateFn>(dlsym(handle_, "SoapySDRDevice_enumerate"));
            kwargs_list_clear_ = reinterpret_cast<SoapySDRKwargsListClearFn>(dlsym(handle_, "SoapySDRKwargsList_clear"));
        }
#endif
        if (handle_ == nullptr || enumerate_ == nullptr || kwargs_list_clear_ == nullptr) {
            unload();
            return false;
        }
        return true;
    }

    [[nodiscard]] std::vector<sdr::devices::core::DeviceInfo> enumerate_devices() const {
        std::vector<sdr::devices::core::DeviceInfo> devices;
        if (!available()) return devices;

        size_t length = 0;
        auto* list = enumerate_(nullptr, &length);
        if (list == nullptr) return devices;

        devices.reserve(length);
        for (size_t i = 0; i < length; ++i) {
            std::string driver;
            std::string label;
            std::string serial;
            for (size_t j = 0; j < list[i].size; ++j) {
                const auto key = std::string(list[i].keys[j] != nullptr ? list[i].keys[j] : "");
                const auto value = std::string(list[i].vals[j] != nullptr ? list[i].vals[j] : "");
                if (key == "driver") driver = value;
                else if (key == "label") label = value;
                else if (key == "serial") serial = value;
            }
            if (label.empty()) label = driver.empty() ? ("Soapy Device " + std::to_string(i)) : driver;
            if (serial.empty()) serial = "soapy-" + std::to_string(i);
            devices.push_back({
                .id = "soapy-" + std::to_string(i),
                .backend = "soapy",
                .model = label,
                .serial = serial,
            });
        }
        kwargs_list_clear_(list, length);
        return devices;
    }

    [[nodiscard]] std::unique_ptr<sdr::devices::core::IRadioDevice> create_radio(const sdr::devices::core::DeviceInfo& info) const {
        return sdr::devices::stub::make_soapy_radio_device(info);
    }

private:
    struct SoapySDRKwargs {
        size_t size;
        char** keys;
        char** vals;
    };

    using SoapySDRKwargsListEnumerateFn = SoapySDRKwargs* (*)(const char* args, size_t* length);
    using SoapySDRKwargsListClearFn = void (*)(SoapySDRKwargs* list, size_t length);

    void unload() {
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
        enumerate_ = nullptr;
        kwargs_list_clear_ = nullptr;
    }

    void* handle_ {nullptr};
    SoapySDRKwargsListEnumerateFn enumerate_ {nullptr};
    SoapySDRKwargsListClearFn kwargs_list_clear_ {nullptr};
};

} // namespace sdr::devices::soapy
