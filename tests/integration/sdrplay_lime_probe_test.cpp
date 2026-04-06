#include "sdr/streaming/interop/session_c_api.hpp"

int main() {
    const int sdrplay = sdr_session_probe_sdrplay();
    if (sdrplay != SDR_SESSION_OK && sdrplay != SDR_SESSION_ERROR_NOT_FOUND) return 1;
    const int lime = sdr_session_probe_lime();
    if (lime != SDR_SESSION_OK && lime != SDR_SESSION_ERROR_NOT_FOUND) return 2;
    return 0;
}
