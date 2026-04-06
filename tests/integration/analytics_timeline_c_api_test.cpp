#include "sdr/analytics/interop/c_api.hpp"
#include "sdr/analytics/db/sqlite_store.hpp"

#include <filesystem>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

int main() {
    const auto db_path = fs::temp_directory_path() / "sdr_analytics_timeline_c_api_test.db";
    fs::remove(db_path);

    sdr::analytics::db::SqliteSessionStore store(db_path);
    const sdr::analytics::db::SessionRecord session{"sess-capi", "fake-001", "2026-04-02T00:00:00Z", 100.0e6, 2.4e6};
    store.insert_session(session);
    store.insert_events(session.id, 42, {{"os_cfar", 42, 100.5e6, -12.0f, -22.0f, 10.0f, 0.95f}});

    SdrSessionTimelineRowC rows[8]{};
    size_t count = 0;
    const auto rc = sdr_query_session_timeline(db_path.string().c_str(), session.id.c_str(), rows, 8, &count);
    if (rc != 0 || count != 1 || rows[0].frame_index != 42 || std::string(rows[0].detector_id) != "os_cfar") {
        std::cerr << "timeline c api failed\n";
        return 1;
    }
    return 0;
}
