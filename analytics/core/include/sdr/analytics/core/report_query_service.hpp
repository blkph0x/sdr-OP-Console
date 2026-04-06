#pragma once

#include "sdr/analytics/core/query_service.hpp"
#include "sdr/analytics/core/trend_query_service.hpp"
#include "sdr/analytics/core/replay_session_service.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace sdr::analytics::core {

struct DashboardOccupancyRow {
    double bin_frequency_hz {0.0};
    std::size_t hit_count {0};
    float mean_power_db {0.0f};
};

struct DashboardSnapshot {
    std::vector<SessionSummary> sessions;
    std::vector<DetectorTrendRow> detector_trends;
    std::vector<DashboardOccupancyRow> top_occupancy;
};

class ReportQueryService {
public:
    explicit ReportQueryService(sdr::analytics::db::SqliteSessionStore& store)
        : replay_service_(store), query_service_(store), trend_service_(store) {}

    [[nodiscard]] DashboardSnapshot build_dashboard(std::size_t max_occupancy_rows = 10) const {
        DashboardSnapshot snapshot;
        snapshot.sessions = query_service_.list_session_summaries();
        snapshot.detector_trends = trend_service_.detector_counts();

        std::vector<DashboardOccupancyRow> rows;
        for (const auto& session : snapshot.sessions) {
            const auto occupancy = replay_service_.list_occupancy(session.session_id);
            for (const auto& bin : occupancy) {
                rows.push_back({bin.bin_frequency_hz, bin.hit_count, bin.mean_power_db});
            }
        }
        std::sort(rows.begin(), rows.end(), [](const auto& lhs, const auto& rhs) {
            if (lhs.hit_count != rhs.hit_count) return lhs.hit_count > rhs.hit_count;
            return lhs.bin_frequency_hz < rhs.bin_frequency_hz;
        });
        if (rows.size() > max_occupancy_rows) rows.resize(max_occupancy_rows);
        snapshot.top_occupancy = std::move(rows);
        return snapshot;
    }

private:
    ReplaySessionService replay_service_;
    QueryService query_service_;
    TrendQueryService trend_service_;
};

} // namespace sdr::analytics::core
