#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "sdr/audio/devices/audio_device_provider.hpp"
#ifdef _WIN32
#include <windows.h>
#include <mmdeviceapi.h>
#include <functiondiscoverykeys_devpkey.h>
#include <propsys.h>
#include <wrl/client.h>
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "propsys.lib")
#endif

#include <stdexcept>
#include <string>
#include <vector>

namespace sdr::audio::devices {

#ifdef _WIN32
using Microsoft::WRL::ComPtr;

namespace {

std::string wide_to_utf8(const wchar_t* value) {
    if (!value) return {};
    const int len = ::WideCharToMultiByte(CP_UTF8, 0, value, -1, nullptr, 0, nullptr, nullptr);
    if (len <= 1) return {};
    std::string out(static_cast<size_t>(len - 1), '\0');
    ::WideCharToMultiByte(CP_UTF8, 0, value, -1, out.data(), len, nullptr, nullptr);
    return out;
}

core::DeviceCapability make_capability(IMMDevice* dev, core::Direction dir, bool is_default) {
    LPWSTR id = nullptr;
    if (FAILED(dev->GetId(&id))) {
        throw std::runtime_error("GetId failed");
    }

    ComPtr<IPropertyStore> props;
    if (FAILED(dev->OpenPropertyStore(STGM_READ, &props))) {
        ::CoTaskMemFree(id);
        throw std::runtime_error("OpenPropertyStore failed");
    }

    PROPVARIANT var_name;
    PropVariantInit(&var_name);
    std::string name = "Unknown Audio Device";
    if (SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &var_name)) && var_name.vt == VT_LPWSTR) {
        name = wide_to_utf8(var_name.pwszVal);
    }
    PropVariantClear(&var_name);

    core::DeviceCapability cap;
    cap.id = wide_to_utf8(id);
    cap.name = name;
    cap.direction = dir;
    cap.is_default = is_default;
    cap.is_virtual = (name.find("VB-Cable") != std::string::npos) || (name.find("CABLE") != std::string::npos) || (name.find("Virtual") != std::string::npos);
    cap.supported_sample_rates = {48000, 44100};
    cap.channels = 2;

    ::CoTaskMemFree(id);
    return cap;
}

std::vector<core::DeviceCapability> enumerate_devices(EDataFlow flow, core::Direction dir) {
    std::vector<core::DeviceCapability> out;

    HRESULT hr = ::CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool uninit = SUCCEEDED(hr);

    ComPtr<IMMDeviceEnumerator> enumerator;
    if (FAILED(::CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                  __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(enumerator.GetAddressOf())))) {
        if (uninit) ::CoUninitialize();
        return out;
    }

    ComPtr<IMMDeviceCollection> collection;
    if (FAILED(enumerator->EnumAudioEndpoints(flow, DEVICE_STATE_ACTIVE, &collection))) {
        if (uninit) ::CoUninitialize();
        return out;
    }

    ComPtr<IMMDevice> default_dev;
    LPWSTR default_id = nullptr;
    if (SUCCEEDED(enumerator->GetDefaultAudioEndpoint(flow, eConsole, &default_dev))) {
        default_dev->GetId(&default_id);
    }
    const std::string default_id_utf8 = wide_to_utf8(default_id);
    if (default_id) ::CoTaskMemFree(default_id);

    UINT count = 0;
    collection->GetCount(&count);
    for (UINT i = 0; i < count; ++i) {
        ComPtr<IMMDevice> dev;
        if (FAILED(collection->Item(i, &dev))) {
            continue;
        }
        LPWSTR current_id = nullptr;
        bool is_default = false;
        if (SUCCEEDED(dev->GetId(&current_id))) {
            is_default = (wide_to_utf8(current_id) == default_id_utf8);
            ::CoTaskMemFree(current_id);
        }
        try {
            out.push_back(make_capability(dev.Get(), dir, is_default));
        } catch (...) {
        }
    }

    if (uninit) ::CoUninitialize();
    return out;
}

} // namespace
#endif

std::vector<core::DeviceCapability> enumerate_output_devices() {
#ifdef _WIN32
    return enumerate_devices(eRender, core::Direction::Output);
#else
    return {{"default_out", "Default Speakers", core::Direction::Output, true, false, {48000, 44100}, 2}};
#endif
}

std::vector<core::DeviceCapability> enumerate_input_devices() {
#ifdef _WIN32
    return enumerate_devices(eCapture, core::Direction::Input);
#else
    return {{"default_in", "Default Microphone", core::Direction::Input, true, false, {48000, 44100}, 2}};
#endif
}

core::DeviceCapability default_output_device() {
    auto items = enumerate_output_devices();
    for (const auto& d : items) if (d.is_default) return d;
    return items.empty() ? core::DeviceCapability{} : items.front();
}

core::DeviceCapability default_input_device() {
    auto items = enumerate_input_devices();
    for (const auto& d : items) if (d.is_default) return d;
    return items.empty() ? core::DeviceCapability{} : items.front();
}

} // namespace sdr::audio::devices
