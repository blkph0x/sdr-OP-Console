#include "sdr/streaming/interop/session_c_api.hpp"

int main() {
    unsigned long long handle = 0;

    int rc = sdr_session_create_bladerf("bladerf-auto", 915e6, 4e6, 3e6, 4096, &handle);
    if (rc == SDR_SESSION_OK) {
        sdr_session_destroy(handle);
    }

    handle = 0;
    rc = sdr_session_create_uhd("usrp-auto", 100e6, 2e6, 2e6, 4096, &handle);
    if (rc == SDR_SESSION_OK) {
        sdr_session_destroy(handle);
    }

    handle = 0;
    rc = sdr_session_create_pluto("pluto-auto", 433.92e6, 2e6, 1.5e6, 4096, &handle);
    if (rc == SDR_SESSION_OK) {
        sdr_session_destroy(handle);
    }

    return 0;
}
