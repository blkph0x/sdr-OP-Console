#include "sdr/streaming/interop/session_c_api.hpp"

int main() {
    unsigned long long handle = 0;
    int rc = sdr_session_create_sdrplay("sdrplay-auto", 100e6, 2e6, 1.5e6, 4096, &handle);
    if (rc == SDR_SESSION_OK) {
        if (handle == 0) return 1;
        if (sdr_session_destroy(handle) != SDR_SESSION_OK) return 2;
    } else if (rc != SDR_SESSION_ERROR_NOT_FOUND) {
        return 3;
    }

    handle = 0;
    rc = sdr_session_create_lime("lime-auto", 433.92e6, 5e6, 5e6, 4096, &handle);
    if (rc == SDR_SESSION_OK) {
        if (handle == 0) return 4;
        if (sdr_session_destroy(handle) != SDR_SESSION_OK) return 5;
    } else if (rc != SDR_SESSION_ERROR_NOT_FOUND) {
        return 6;
    }
    return 0;
}
