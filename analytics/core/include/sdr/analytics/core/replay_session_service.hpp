#pragma once

#include "sdr/analytics/db/sqlite_store.hpp"
#include "sdr/analytics/core/query_service.hpp"
#include "sdr/analytics/core/event_analytics.hpp"
#include "sdr/detection/core/detector_types.hpp"

#include <sqlite3.h>

#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

namespace sdr::analytics::core {

struct SessionDetectionRow {
    std::string detector_id;
    std::uint64_t frame_index {0};
    double frequency_hz {0.0};
    float power_db {0.0f};
    float threshold_db {0.0f};
    float snr_db {0.0f};
    float confidence {0.0f};
};

struct ReplayWorkspaceModel {
    SessionSummary session;
    std::vector<SessionDetectionRow> detections;
    std::vector<OccupancyBinSummary> occupancy;
};

class ReplaySessionService {
public:
    explicit ReplaySessionService(sdr::analytics::db::SqliteSessionStore& store)
        : store_(store), query_service_(store) {}

    [[nodiscard]] std::vector<SessionDetectionRow> list_detections(std::string_view session_id) const {
        constexpr const char* sql =
            "SELECT detector_id, frame_index, frequency_hz, power_db, threshold_db, snr_db, confidence "
            "FROM events WHERE session_id = ? ORDER BY frame_index ASC, frequency_hz ASC;";
        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(store_.raw(), sql, -1, &statement, nullptr) != SQLITE_OK) {
            throw std::runtime_error("failed to prepare detections query");
        }
        bind_text(statement, 1, session_id);
        std::vector<SessionDetectionRow> rows;
        while (sqlite3_step(statement) == SQLITE_ROW) {
            SessionDetectionRow row;
            row.detector_id = text_column(statement, 0);
            row.frame_index = static_cast<std::uint64_t>(sqlite3_column_int64(statement, 1));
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

    [[nodiscard]] std::vector<OccupancyBinSummary> list_occupancy(std::string_view session_id) const {
        constexpr const char* sql =
            "SELECT bin_hz, hit_count, mean_power_db FROM occupancy_bins WHERE session_id = ? ORDER BY hit_count DESC, bin_hz ASC;";
        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(store_.raw(), sql, -1, &statement, nullptr) != SQLITE_OK) {
            throw std::runtime_error("failed to prepare occupancy query");
        }
        bind_text(statement, 1, session_id);
        std::vector<OccupancyBinSummary> rows;
        while (sqlite3_step(statement) == SQLITE_ROW) {
            rows.push_back({
                .bin_frequency_hz = sqlite3_column_double(statement, 0),
                .hit_count = static_cast<std::size_t>(sqlite3_column_int64(statement, 1)),
                .mean_power_db = static_cast<float>(sqlite3_column_double(statement, 2)),
            });
        }
        sqlite3_finalize(statement);
        return rows;
    }

    [[nodiscard]] ReplayWorkspaceModel load_workspace(std::string_view session_id) const {
        auto summaries = query_service_.list_session_summaries();
        const auto it = std::find_if(summaries.begin(), summaries.end(), [&](const SessionSummary& item) {
            return item.session_id == session_id;
        });
        if (it == summaries.end()) {
            throw std::runtime_error("session not found");
        }
        return ReplayWorkspaceModel{*it, list_detections(session_id), list_occupancy(session_id)};
    }

private:
    static void bind_text(sqlite3_stmt* statement, int index, std::string_view value) {
        if (sqlite3_bind_text(statement, index, value.data(), static_cast<int>(value.size()), SQLITE_TRANSIENT) != SQLITE_OK) {
            throw std::runtime_error("failed to bind sqlite text");
        }
    }

    static std::string text_column(sqlite3_stmt* statement, int index) {
        const auto* text = reinterpret_cast<const char*>(sqlite3_column_text(statement, index));
        return text != nullptr ? text : "";
    }

    sdr::analytics::db::SqliteSessionStore& store_;
    QueryService query_service_;
};

} // namespace sdr::analytics::core
