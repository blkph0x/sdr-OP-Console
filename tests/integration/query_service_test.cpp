#include "sdr/analytics/core/query_service.hpp"

#include <cassert>
#include <filesystem>

int main() {
    namespace fs = std::filesystem;
    const auto db_path = fs::temp_directory_path() / "sdr_query_service_test.db";
    fs::remove(db_path);

    sdr::analytics::db::SqliteSessionStore store(db_path);
    store.insert_session({"s1", "fake-001", "2026-04-01T00:00:00Z", 100e6, 2e6});
    store.insert_events("s1", 1, {{"det", 1, 100.1e6, -20.0f, -30.0f, 10.0f, 0.9f}});
    store.replace_occupancy("s1", {{100.1e6, 3, -22.0}});

    sdr::analytics::core::QueryService service(store);
    const auto sessions = service.list_session_summaries();
    assert(sessions.size() == 1U);
    assert(sessions.front().event_count == 1U);
    assert(sessions.front().occupancy_bins == 1U);
    return 0;
}
