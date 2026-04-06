#include "sdr/streaming/interop/session_c_api.hpp"
#include "sdr/detection/interop/preset_c_api.hpp"

#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <thread>
#include <vector>

int main() {
    const auto path = std::filesystem::temp_directory_path() / "live_detector_runtime_preset.txt";

    SdrDetectorPresetC preset{};
    std::snprintf(preset.name, sizeof(preset.name), "%s", "Live Fixed Threshold");
    std::snprintf(preset.detector_id, sizeof(preset.detector_id), "%s", "fixed_threshold");
    preset.enabled = 1;

    SdrDetectorParameterC parameters[2]{};
    std::snprintf(parameters[0].key, sizeof(parameters[0].key), "%s", "threshold_db");
    std::snprintf(parameters[0].value, sizeof(parameters[0].value), "%s", "-40");
    std::snprintf(parameters[1].key, sizeof(parameters[1].key), "%s", "min_snr_db");
    std::snprintf(parameters[1].value, sizeof(parameters[1].value), "%s", "3");
    assert(sdr_detector_preset_save(path.string().c_str(), &preset, parameters, 2) == 0);

    unsigned long long handle = 0;
    assert(sdr_session_create_fake("fake-live-detector", 100000000.0, 2000000.0, 1500000.0, 4096, &handle) == 0);
    assert(sdr_session_apply_detector_preset_file(handle, path.string().c_str()) == 0);
    assert(sdr_session_start(handle) == 0);

    SdrLiveDetectionSummaryC summary{};
    bool got_detection = false;
    for (int i = 0; i < 8; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(4));
        SdrSessionPacketInfoC packet{};
        assert(sdr_session_read_packet(handle, &packet) == 0);
        if (sdr_session_get_latest_detection_summary(handle, &summary) == 0 && summary.event_count > 0) {
            got_detection = true;
            break;
        }
    }
    assert(got_detection);
    assert(summary.trace_count > 0);
    assert(summary.strongest_confidence > 0.0f);

    std::vector<float> thresholds(2048);
    std::size_t threshold_count = 0;
    assert(sdr_session_get_latest_threshold_trace(handle, "fixed-threshold", thresholds.data(), thresholds.size(), &threshold_count) == 0);
    assert(threshold_count > 0);

    assert(sdr_session_stop(handle) == 0);
    assert(sdr_session_destroy(handle) == 0);
    return 0;
}
