#include "sdr/analytics/core/event_analytics.hpp"
#include "sdr/analytics/db/sqlite_store.hpp"

#include <filesystem>
#include <iostream>
#include <vector>

int main() {
    namespace analytics_db = sdr::analytics::db;
    namespace analytics_core = sdr::analytics::core;
    namespace detection = sdr::detection::core;
    namespace fs = std::filesystem;

    const auto db_path = fs::temp_directory_path() / "sdr_session_store_test.db";
    fs::remove(db_path);

    analytics_db::SqliteSessionStore store(db_path);
    store.insert_session({"sess-001", "fake-001", "2026-04-01T00:00:00Z", 100e6, 2e6});
    std::vector<detection::DetectionEvent> events {{"fixed_threshold", 10, 100.1e6, -20.0f, -35.0f, 15.0f, 0.9f}};
    store.insert_events("sess-001", 1, events);
    const auto occupancy = analytics_core::EventAnalytics::build_occupancy(events, 25'000.0);
    store.replace_occupancy("sess-001", occupancy);

    if (store.count_rows("sessions") != 1U || store.count_rows("events") != 1U || store.count_rows("occupancy_bins") != occupancy.size()) {
        std::cerr << "unexpected sqlite counts\n";
        return 1;
    }

    const auto ids = store.session_ids();
    if (ids.size() != 1U || ids.front() != "sess-001") {
        std::cerr << "unexpected session ids\n";
        return 1;
    }

    return 0;
}
