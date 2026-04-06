#include "sdr/analytics/core/report_query_service.hpp"
#include "sdr/analytics/db/sqlite_store.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>

int main() {
    namespace fs = std::filesystem;
    const auto db_path = fs::temp_directory_path() / "sdr_report_query_service_test.db";
    fs::remove(db_path);

    sdr::analytics::db::SqliteSessionStore store(db_path);
    store.insert_session({"session-a", "fake-001", "2026-04-01T00:00:00Z", 100e6, 2e6});
    store.insert_events("session-a", 1, {
        {.detector_id = "fixed_threshold", .absolute_frequency_hz = 100.1e6, .power_db = -30.0f, .threshold_db = -50.0f, .snr_db = 20.0f, .confidence = 0.9f},
        {.detector_id = "ca_cfar", .absolute_frequency_hz = 100.2e6, .power_db = -25.0f, .threshold_db = -45.0f, .snr_db = 18.0f, .confidence = 0.8f},
    });
    store.replace_occupancy("session-a", {
        {.bin_frequency_hz = 100.1e6, .hit_count = 5, .mean_power_db = -31.0f},
        {.bin_frequency_hz = 100.3e6, .hit_count = 2, .mean_power_db = -41.0f},
    });

    sdr::analytics::core::ReportQueryService service(store);
    const auto dashboard = service.build_dashboard();
    assert(dashboard.sessions.size() == 1);
    assert(dashboard.detector_trends.size() == 2);
    assert(!dashboard.top_occupancy.empty());
    assert(dashboard.top_occupancy.front().hit_count == 5);

    std::cout << "report query service test passed\n";
    return 0;
}
