#include "sdr/streaming/interop/session_c_api.hpp"

#include <cassert>
#include <chrono>
#include <thread>
#include <vector>

int main() {
    unsigned long long handle = 0;
    assert(sdr_session_create_fake("fake-session-visual", 100000000.0, 2000000.0, 1500000.0, 4096, &handle) == 0);
    assert(sdr_session_start(handle) == 0);

    assert(sdr_session_add_scan_range(handle, 100000000.0, 100400000.0, 200000.0, 2) == 0);
    SdrScanTargetC target{};
    assert(sdr_session_step_scan(handle, &target) == 0);
    assert(target.center_frequency_hz >= 100000000.0);

    for (int i = 0; i < 4; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(3));
        SdrSessionPacketInfoC packet{};
        assert(sdr_session_read_packet(handle, &packet) == 0);
    }

    std::vector<float> spectrum(1024);
    SdrSpectrumSnapshotC spectrum_snapshot{};
    assert(sdr_session_get_latest_spectrum(handle, spectrum.data(), spectrum.size(), &spectrum_snapshot) == 0);
    assert(spectrum_snapshot.bin_count > 0);

    std::vector<float> waterfall(64 * 1024);
    SdrWaterfallSnapshotC waterfall_snapshot{};
    assert(sdr_session_get_waterfall(handle, waterfall.data(), 64, 1024, &waterfall_snapshot) == 0);
    assert(waterfall_snapshot.row_count > 0);
    assert(waterfall_snapshot.column_count > 0);

    assert(sdr_session_stop(handle) == 0);
    assert(sdr_session_destroy(handle) == 0);
    return 0;
}
