#pragma once

#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace sdr::devices::uhd {

class UhdDynamicProbe {
public:
    [[nodiscard]] bool probe() const {
#if defined(_WIN32)
        static constexpr const char* kCandidates[] = {"uhd.dll", "libuhd.dll"};
#else
        static constexpr const char* kCandidates[] = {"libuhd.so", "libuhd.so.4", "libuhd.dylib"};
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

} // namespace sdr::devices::uhd
