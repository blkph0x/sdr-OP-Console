#include "sdr/analytics/interop/c_api.hpp"

#include "sdr/analytics/db/sqlite_store.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>

int main() {
    namespace fs = std::filesystem;
    const auto db_path = fs::temp_directory_path() / "sdr_replay_workspace_c_api_test.db";
    fs::remove(db_path);

    sdr::analytics::db::SqliteSessionStore store(db_path);
    store.insert_session({"session-r", "rtl-002", "2026-04-01T02:00:00Z", 144.39e6, 2.4e6});
    store.insert_events("session-r", 10, {
        {.detector_id = "fixed_threshold", .absolute_frequency_hz = 144.3905e6, .power_db = -33.0f, .threshold_db = -51.0f, .snr_db = 18.0f, .confidence = 0.92f},
        {.detector_id = "os_cfar", .absolute_frequency_hz = 144.3910e6, .power_db = -30.0f, .threshold_db = -49.0f, .snr_db = 19.0f, .confidence = 0.88f},
    });
    store.replace_occupancy("session-r", {
        {.bin_frequency_hz = 144.3905e6, .hit_count = 4, .mean_power_db = -34.0f},
        {.bin_frequency_hz = 144.3910e6, .hit_count = 2, .mean_power_db = -35.5f},
    });

    SdrSessionSummaryC session{};
    SdrReplayDetectionRowC detections[8] {};
    SdrOccupancyRowC occupancy[8] {};
    size_t detection_count = 0;
    size_t occupancy_count = 0;

    const auto rc = sdr_load_replay_workspace(
        db_path.string().c_str(),
        "session-r",
        &session,
        detections,
        8,
        &detection_count,
        occupancy,
        8,
        &occupancy_count);

    assert(rc == 0);
    assert(std::string(session.session_id) == "session-r");
    assert(detection_count == 2);
    assert(std::string(detections[0].detector_id) == "fixed_threshold");
    assert(occupancy_count == 2);
    assert(occupancy[0].hit_count == 4);

    std::cout << "replay workspace c api test passed\n";
    return 0;
}
