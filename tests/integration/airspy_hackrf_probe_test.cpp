#include "sdr/streaming/interop/session_c_api.hpp"

#include <cassert>

int main() {
    const auto airspy_rc = sdr_session_probe_airspy();
    assert(airspy_rc == SDR_SESSION_OK || airspy_rc == SDR_SESSION_ERROR_NOT_FOUND);

    const auto hackrf_rc = sdr_session_probe_hackrf();
    assert(hackrf_rc == SDR_SESSION_OK || hackrf_rc == SDR_SESSION_ERROR_NOT_FOUND);
    return 0;
}
