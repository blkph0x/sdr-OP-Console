#include "sdr/analytics/core/trend_query_service.hpp"
#include "sdr/analytics/db/sqlite_store.hpp"

#include <filesystem>
#include <iostream>

int main() {
    const auto path = std::filesystem::temp_directory_path() / "sdr_trend_query_test.sqlite";
    std::filesystem::remove(path);

    sdr::analytics::db::SqliteSessionStore store(path);
    store.insert_session({"session-a", "fake-1", "2026-04-01T12:00:00Z", 100'000'000.0, 2'000'000.0});
    store.insert_session({"session-b", "fake-2", "2026-04-01T12:05:00Z", 101'000'000.0, 2'000'000.0});

    store.insert_events("session-a", 1, {{.detector_id = "fixed", .bin_index = 0, .absolute_frequency_hz = 100'100'000.0, .power_db = -10.0f, .threshold_db = -20.0f, .snr_db = 10.0f, .confidence = 0.9f}});
    store.insert_events("session-b", 2, {
        {.detector_id = "fixed", .bin_index = 0, .absolute_frequency_hz = 100'200'000.0, .power_db = -11.0f, .threshold_db = -20.0f, .snr_db = 9.0f, .confidence = 0.88f},
        {.detector_id = "cfar", .bin_index = 1, .absolute_frequency_hz = 101'100'000.0, .power_db = -13.0f, .threshold_db = -21.0f, .snr_db = 8.0f, .confidence = 0.8f},
    });

    sdr::analytics::core::TrendQueryService service(store);
    const auto trends = service.detector_counts();
    if (trends.size() != 2U) {
        std::cerr << "unexpected detector trend count\n";
        return 1;
    }
    if (trends.front().detector_id != "fixed" || trends.front().event_count != 2U) {
        std::cerr << "fixed detector should rank first\n";
        return 1;
    }
    std::filesystem::remove(path);
    return 0;
}
