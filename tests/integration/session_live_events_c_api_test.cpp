#include "sdr/streaming/interop/session_c_api.hpp"

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <thread>
#include <vector>

int main() {
    const auto preset_path = std::filesystem::temp_directory_path() / "sdr_live_events_preset.txt";
    {
        std::ofstream out(preset_path);
        out << "name=Live Events\n";
        out << "detector_id=fixed-threshold\n";
        out << "enabled=true\n";
        out << "param.threshold_db=-120\n";
        out << "param.min_snr_db=0\n";
    }

    unsigned long long handle = 0;
    assert(sdr_session_create_fake("fake-live-events", 100000000.0, 2000000.0, 1500000.0, 4096, &handle) == 0);
    assert(handle != 0);
    assert(sdr_session_apply_detector_preset_file(handle, preset_path.string().c_str()) == 0);
    assert(sdr_session_start(handle) == 0);

    bool got_events = false;
    for (int i = 0; i < 12; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(4));
        SdrSessionPacketInfoC packet{};
        assert(sdr_session_read_packet(handle, &packet) == 0);
        SdrLiveDetectionSummaryC summary{};
        assert(sdr_session_get_latest_detection_summary(handle, &summary) == 0);
        if (summary.event_count > 0) {
            got_events = true;
            break;
        }
    }
    assert(got_events);

    std::vector<SdrLiveDetectionEventC> events(32);
    size_t event_count = 0;
    assert(sdr_session_get_latest_detection_events(handle, events.data(), events.size(), &event_count) == 0);
    assert(event_count > 0);
    assert(events[0].absolute_frequency_hz > 0.0);

    std::vector<SdrMarkerOverlayC> markers(32);
    size_t marker_count = 0;
    assert(sdr_session_get_latest_marker_overlays(handle, markers.data(), markers.size(), &marker_count) == 0);
    assert(marker_count > 0);
    assert(markers[0].frequency_hz > 0.0);

    assert(sdr_session_stop(handle) == 0);
    assert(sdr_session_destroy(handle) == 0);
    std::filesystem::remove(preset_path);
    return 0;
}
