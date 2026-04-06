#pragma once

#include <string>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace sdr::devices::hackrf {

class HackrfDynamicProbe {
public:
    ~HackrfDynamicProbe() { unload(); }

    bool probe() {
        unload();
#if defined(_WIN32)
        for (const auto* candidate : {"hackrf.dll", "libhackrf.so", "libhackrf.dylib"}) {
            handle_ = LoadLibraryA(candidate);
            if (handle_ != nullptr) { library_name_ = candidate; return true; }
        }
#else
        for (const auto* candidate : {"hackrf.dll", "libhackrf.so", "libhackrf.dylib"}) {
            handle_ = dlopen(candidate, RTLD_LAZY);
            if (handle_ != nullptr) { library_name_ = candidate; return true; }
        }
#endif
        return false;
    }

    void unload() {
#if defined(_WIN32)
        if (handle_ != nullptr) FreeLibrary(static_cast<HMODULE>(handle_));
#else
        if (handle_ != nullptr) dlclose(handle_);
#endif
        handle_ = nullptr;
        library_name_.clear();
    }

    [[nodiscard]] bool available() const { return handle_ != nullptr; }
    [[nodiscard]] std::string library_name() const { return library_name_; }

private:
    void* handle_ {nullptr};
    std::string library_name_;
};

} // namespace sdr::devices::hackrf
