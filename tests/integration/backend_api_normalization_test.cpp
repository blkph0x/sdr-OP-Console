#include <sdr/streaming/interop/session_c_api.hpp>

#include <cassert>

namespace {
using CreateFn = int (*)(const char*, double, double, double, size_t, unsigned long long*);

void expect_invalid_args(CreateFn fn, const char* id) {
    unsigned long long handle = 123;
    int rc = fn(id, 100e6, 2e6, 1.5e6, 0, &handle);
    assert(rc == SDR_SESSION_ERROR_INVALID_ARGUMENT);
    assert(handle == 123);

    rc = fn(id, 0.0, 2e6, 1.5e6, 4096, &handle);
    assert(rc == SDR_SESSION_ERROR_INVALID_ARGUMENT);

    rc = fn(id, 100e6, 2e6, 1.5e6, 4096, nullptr);
    assert(rc == SDR_SESSION_ERROR_INVALID_ARGUMENT);
}
}

int main() {
    // Probe API normalization: every shipped backend has a callable probe entrypoint.
    (void)sdr_session_probe_rtl();
    (void)sdr_session_probe_soapy();
    (void)sdr_session_probe_airspy();
    (void)sdr_session_probe_hackrf();
    (void)sdr_session_probe_sdrplay();
    (void)sdr_session_probe_lime();
    (void)sdr_session_probe_bladerf();
    (void)sdr_session_probe_uhd();
    (void)sdr_session_probe_pluto();

    // Creation API normalization: every backend rejects the same malformed inputs.
    expect_invalid_args(&sdr_session_create_fake, "fake");
    expect_invalid_args(&sdr_session_create_rtl, "rtl");
    expect_invalid_args(&sdr_session_create_soapy, "soapy");
    expect_invalid_args(&sdr_session_create_airspy, "airspy");
    expect_invalid_args(&sdr_session_create_hackrf, "hackrf");
    expect_invalid_args(&sdr_session_create_sdrplay, "sdrplay");
    expect_invalid_args(&sdr_session_create_lime, "lime");
    expect_invalid_args(&sdr_session_create_bladerf, "bladerf");
    expect_invalid_args(&sdr_session_create_uhd, "uhd");
    expect_invalid_args(&sdr_session_create_pluto, "pluto");

    return 0;
}
