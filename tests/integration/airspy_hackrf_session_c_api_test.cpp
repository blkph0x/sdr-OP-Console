#include "sdr/streaming/interop/session_c_api.hpp"

#include <iostream>

int main() {
    unsigned long long handle = 0;

    const auto airspy_probe = sdr_session_probe_airspy();
    const auto airspy_create = sdr_session_create_airspy("airspy-0", 100'000'000.0, 10'000'000.0, 10'000'000.0, 4096, &handle);
    if (airspy_probe == SDR_SESSION_OK) {
        if (airspy_create != SDR_SESSION_OK || handle == 0) {
            std::cerr << "airspy create failed after successful probe\n";
            return 1;
        }
        if (sdr_session_destroy(handle) != SDR_SESSION_OK) {
            std::cerr << "airspy destroy failed\n";
            return 1;
        }
    } else if (airspy_create != SDR_SESSION_ERROR_NOT_FOUND) {
        std::cerr << "airspy create should fail cleanly when runtime is unavailable\n";
        return 1;
    }

    handle = 0;
    const auto hackrf_probe = sdr_session_probe_hackrf();
    const auto hackrf_create = sdr_session_create_hackrf("hackrf-0", 100'000'000.0, 10'000'000.0, 10'000'000.0, 4096, &handle);
    if (hackrf_probe == SDR_SESSION_OK) {
        if (hackrf_create != SDR_SESSION_OK || handle == 0) {
            std::cerr << "hackrf create failed after successful probe\n";
            return 1;
        }
        if (sdr_session_destroy(handle) != SDR_SESSION_OK) {
            std::cerr << "hackrf destroy failed\n";
            return 1;
        }
    } else if (hackrf_create != SDR_SESSION_ERROR_NOT_FOUND) {
        std::cerr << "hackrf create should fail cleanly when runtime is unavailable\n";
        return 1;
    }

    return 0;
}
