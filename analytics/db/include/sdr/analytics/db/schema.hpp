#pragma once

#include <string>
#include <vector>

namespace sdr::analytics::db {

class Schema {
public:
    static constexpr int sqlite_user_version() noexcept { return 1; }

    static std::vector<std::string> sqlite_ddl() {
        return {
            "PRAGMA foreign_keys = ON;",
            "PRAGMA journal_mode = WAL;",
            "CREATE TABLE IF NOT EXISTS sessions (id TEXT PRIMARY KEY, device_id TEXT NOT NULL, started_utc TEXT NOT NULL, center_frequency_hz REAL NOT NULL, sample_rate_sps REAL NOT NULL);",
            "CREATE TABLE IF NOT EXISTS events (id INTEGER PRIMARY KEY AUTOINCREMENT, session_id TEXT NOT NULL, detector_id TEXT NOT NULL, frame_index INTEGER NOT NULL, frequency_hz REAL NOT NULL, power_db REAL NOT NULL, threshold_db REAL NOT NULL, snr_db REAL NOT NULL, confidence REAL NOT NULL, FOREIGN KEY(session_id) REFERENCES sessions(id));",
            "CREATE TABLE IF NOT EXISTS occupancy_bins (session_id TEXT NOT NULL, bin_hz REAL NOT NULL, hit_count INTEGER NOT NULL, mean_power_db REAL NOT NULL, PRIMARY KEY(session_id, bin_hz));",
            "CREATE INDEX IF NOT EXISTS idx_events_session_detector ON events(session_id, detector_id);",
            "CREATE INDEX IF NOT EXISTS idx_events_frequency ON events(frequency_hz);"
        };
    }
};

} // namespace sdr::analytics::db
