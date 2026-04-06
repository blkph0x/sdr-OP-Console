#include "sdr/streaming/interop/session_c_api.hpp"

int main() {
    (void)sdr_session_probe_bladerf();
    (void)sdr_session_probe_uhd();
    (void)sdr_session_probe_pluto();
    return 0;
}
