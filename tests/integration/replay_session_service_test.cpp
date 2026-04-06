#include "sdr/analytics/core/replay_session_service.hpp"
#include "sdr/analytics/db/sqlite_store.hpp"

#include <filesystem>
#include <iostream>

int main() {
    const auto path = std::filesystem::temp_directory_path() / "sdr_replay_workspace_test.sqlite";
    std::filesystem::remove(path);

    sdr::analytics::db::SqliteSessionStore store(path);
    store.insert_session({"session-a", "fake-1", "2026-04-01T12:00:00Z", 100'000'000.0, 2'000'000.0});

    std::vector<sdr::detection::core::DetectionEvent> events{
        {.detector_id = "fixed", .bin_index = 10, .absolute_frequency_hz = 100'100'000.0, .power_db = -12.0f, .threshold_db = -20.0f, .snr_db = 8.0f, .confidence = 0.9f},
        {.detector_id = "cfar", .bin_index = 11, .absolute_frequency_hz = 100'200'000.0, .power_db = -11.0f, .threshold_db = -19.0f, .snr_db = 7.5f, .confidence = 0.85f},
    };
    store.insert_events("session-a", 42, events);
    store.replace_occupancy("session-a", {{100'100'000.0, 4, -12.5f}, {100'200'000.0, 2, -14.0f}});

    sdr::analytics::core::ReplaySessionService service(store);
    const auto workspace = service.load_workspace("session-a");
    if (workspace.session.session_id != "session-a") {
        std::cerr << "wrong session summary\n";
        return 1;
    }
    if (workspace.detections.size() != 2U || workspace.occupancy.size() != 2U) {
        std::cerr << "unexpected workspace row counts\n";
        return 1;
    }
    if (workspace.detections.front().frame_index != 42U) {
        std::cerr << "frame index not preserved\n";
        return 1;
    }
    std::filesystem::remove(path);
    return 0;
}
