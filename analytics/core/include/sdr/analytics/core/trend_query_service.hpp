#pragma once

#include "sdr/analytics/db/sqlite_store.hpp"

#include <sqlite3.h>

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace sdr::analytics::core {

struct DetectorTrendRow {
    std::string detector_id;
    std::size_t event_count {0};
    double mean_frequency_hz {0.0};
    double mean_snr_db {0.0};
};

class TrendQueryService {
public:
    explicit TrendQueryService(sdr::analytics::db::SqliteSessionStore& store)
        : store_(store) {}

    [[nodiscard]] std::vector<DetectorTrendRow> detector_counts() const {
        constexpr const char* sql =
            "SELECT detector_id, COUNT(*), AVG(frequency_hz), AVG(snr_db) "
            "FROM events GROUP BY detector_id ORDER BY COUNT(*) DESC, detector_id ASC;";
        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(store_.raw(), sql, -1, &statement, nullptr) != SQLITE_OK) {
            throw std::runtime_error("failed to prepare detector trend query");
        }
        std::vector<DetectorTrendRow> rows;
        while (sqlite3_step(statement) == SQLITE_ROW) {
            DetectorTrendRow row;
            const auto* text = reinterpret_cast<const char*>(sqlite3_column_text(statement, 0));
            row.detector_id = text != nullptr ? text : "";
            row.event_count = static_cast<std::size_t>(sqlite3_column_int64(statement, 1));
            row.mean_frequency_hz = sqlite3_column_double(statement, 2);
            row.mean_snr_db = sqlite3_column_double(statement, 3);
            rows.push_back(std::move(row));
        }
        sqlite3_finalize(statement);
        return rows;
    }

private:
    sdr::analytics::db::SqliteSessionStore& store_;
};

} // namespace sdr::analytics::core
