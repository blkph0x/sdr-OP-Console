#pragma once

#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace sdr::devices::sdrplay {

class SdrplayDynamicProbe {
public:
    [[nodiscard]] bool probe() const {
#if defined(_WIN32)
        static constexpr const char* kCandidates[] = {"sdrplay_api.dll", "libsdrplay_api.dll"};
#else
        static constexpr const char* kCandidates[] = {"libsdrplay_api.so", "libsdrplay_api.so.3", "libsdrplay_api.dylib"};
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

} // namespace sdr::devices::sdrplay
