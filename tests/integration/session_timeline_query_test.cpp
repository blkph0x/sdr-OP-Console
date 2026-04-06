#include "sdr/analytics/core/session_timeline_service.hpp"
#include "sdr/analytics/db/sqlite_store.hpp"

#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

int main() {
    const auto db_path = fs::temp_directory_path() / "sdr_session_timeline_query_test.db";
    fs::remove(db_path);

    sdr::analytics::db::SqliteSessionStore store(db_path);
    const sdr::analytics::db::SessionRecord session{"sess-timeline", "rtl-001", "2026-04-02T00:00:00Z", 100.0e6, 2.4e6};
    store.insert_session(session);
    store.insert_events(session.id, 10, {{"fixed_threshold", 10, 100.1e6, -20.0f, -30.0f, 10.0f, 0.8f}});
    store.insert_events(session.id, 11, {{"ca_cfar", 11, 100.2e6, -18.0f, -28.0f, 9.0f, 0.9f}});

    sdr::analytics::core::SessionTimelineService service(store);
    const auto rows = service.list_timeline(session.id, 8);
    if (rows.size() != 2 || rows[0].frame_index != 10 || rows[1].detector_id != "ca_cfar") {
        std::cerr << "timeline query failed\n";
        return 1;
    }
    return 0;
}
