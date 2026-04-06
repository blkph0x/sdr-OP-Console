#pragma once

#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace sdr::devices::bladerf {

class BladerfDynamicProbe {
public:
    [[nodiscard]] bool probe() const {
#if defined(_WIN32)
        static constexpr const char* kCandidates[] = {"bladeRF.dll", "libbladeRF.dll"};
#else
        static constexpr const char* kCandidates[] = {"libbladeRF.so", "libbladeRF.so.2", "libbladeRF.dylib"};
#endif
        for (const auto* candidate : kCandidates) {
#if defined(_WIN32)
            if (HMODULE handle = LoadLibraryA(candidate)) {
                FreeLibrary(handle);
                return true;
            }
#else
            if (void* handle = dlopen(candidate, RTLD_LAZY)) {
                dlclose(handle);
                return true;
            }
#endif
        }
        return false;
    }
};

} // namespace sdr::devices::bladerf
