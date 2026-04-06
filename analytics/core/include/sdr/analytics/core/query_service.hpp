#pragma once

#include "sdr/analytics/db/sqlite_store.hpp"

#include <sqlite3.h>

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace sdr::analytics::core {

struct SessionSummary {
    std::string session_id;
    std::string device_id;
    std::size_t event_count {0};
    std::size_t occupancy_bins {0};
    double min_frequency_hz {0.0};
    double max_frequency_hz {0.0};
};

class QueryService {
public:
    explicit QueryService(sdr::analytics::db::SqliteSessionStore& store)
        : store_(store) {}

    [[nodiscard]] std::vector<SessionSummary> list_session_summaries() const {
        constexpr const char* sql =
            "SELECT s.id, s.device_id, "
            "(SELECT COUNT(*) FROM events e WHERE e.session_id = s.id), "
            "(SELECT COUNT(*) FROM occupancy_bins o WHERE o.session_id = s.id), "
            "COALESCE((SELECT MIN(e.frequency_hz) FROM events e WHERE e.session_id = s.id), 0), "
            "COALESCE((SELECT MAX(e.frequency_hz) FROM events e WHERE e.session_id = s.id), 0) "
            "FROM sessions s "
            "ORDER BY s.started_utc ASC;";

        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(store_.raw(), sql, -1, &statement, nullptr) != SQLITE_OK) {
            throw std::runtime_error("failed to prepare session summary query");
        }

        std::vector<SessionSummary> results;
        while (sqlite3_step(statement) == SQLITE_ROW) {
            SessionSummary summary;
            summary.session_id = reinterpret_cast<const char*>(sqlite3_column_text(statement, 0));
            summary.device_id = reinterpret_cast<const char*>(sqlite3_column_text(statement, 1));
            summary.event_count = static_cast<std::size_t>(sqlite3_column_int64(statement, 2));
            summary.occupancy_bins = static_cast<std::size_t>(sqlite3_column_int64(statement, 3));
            summary.min_frequency_hz = sqlite3_column_double(statement, 4);
            summary.max_frequency_hz = sqlite3_column_double(statement, 5);
            results.push_back(std::move(summary));
        }
        sqlite3_finalize(statement);
        return results;
    }

private:
    sdr::analytics::db::SqliteSessionStore& store_;
};

} // namespace sdr::analytics::core
