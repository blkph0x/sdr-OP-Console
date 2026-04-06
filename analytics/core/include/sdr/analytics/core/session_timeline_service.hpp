#pragma once

#include "sdr/analytics/db/sqlite_store.hpp"

#include <sqlite3.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace sdr::analytics::core {

struct SessionTimelineRow {
    std::uint64_t frame_index {0};
    std::string detector_id;
    double frequency_hz {0.0};
    float power_db {0.0f};
    float threshold_db {0.0f};
    float snr_db {0.0f};
    float confidence {0.0f};
};

class SessionTimelineService {
public:
    explicit SessionTimelineService(sdr::analytics::db::SqliteSessionStore& store)
        : store_(store) {}

    [[nodiscard]] std::vector<SessionTimelineRow> list_timeline(std::string_view session_id, std::size_t max_rows = 512) const {
        constexpr const char* sql =
            "SELECT frame_index, detector_id, frequency_hz, power_db, threshold_db, snr_db, confidence "
            "FROM events WHERE session_id = ? ORDER BY frame_index ASC, frequency_hz ASC LIMIT ?;";
        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(store_.raw(), sql, -1, &statement, nullptr) != SQLITE_OK) {
            throw std::runtime_error("failed to prepare session timeline query");
        }
        const auto session_key = std::string(session_id);
        sqlite3_bind_text(statement, 1, session_key.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(statement, 2, static_cast<sqlite3_int64>(max_rows));

        std::vector<SessionTimelineRow> rows;
        while (sqlite3_step(statement) == SQLITE_ROW) {
            SessionTimelineRow row;
            row.frame_index = static_cast<std::uint64_t>(sqlite3_column_int64(statement, 0));
            row.detector_id = reinterpret_cast<const char*>(sqlite3_column_text(statement, 1));
            row.frequency_hz = sqlite3_column_double(statement, 2);
            row.power_db = static_cast<float>(sqlite3_column_double(statement, 3));
            row.threshold_db = static_cast<float>(sqlite3_column_double(statement, 4));
            row.snr_db = static_cast<float>(sqlite3_column_double(statement, 5));
            row.confidence = static_cast<float>(sqlite3_column_double(statement, 6));
            rows.push_back(std::move(row));
        }
        sqlite3_finalize(statement);
        return rows;
    }

private:
    sdr::analytics::db::SqliteSessionStore& store_;
};

} // namespace sdr::analytics::core
