#include "sdr/analytics/core/event_analytics.hpp"
#include "sdr/analytics/db/schema.hpp"

#include <cassert>
#include <string>
#include <vector>

int main() {
    const auto ddl = sdr::analytics::db::Schema::sqlite_ddl();
    assert(ddl.size() >= 3);
    assert(ddl.front().find("CREATE TABLE IF NOT EXISTS sessions") != std::string::npos);

    std::vector<sdr::detection::core::DetectionEvent> events {
        {.detector_id = "fixed", .absolute_frequency_hz = 1000.0, .power_db = -30.0f},
        {.detector_id = "fixed", .absolute_frequency_hz = 1100.0, .power_db = -20.0f},
        {.detector_id = "fixed", .absolute_frequency_hz = 3100.0, .power_db = -10.0f},
    };

    const auto bins = sdr::analytics::core::EventAnalytics::build_occupancy(events, 1000.0);
    assert(bins.size() == 2);
    assert(bins[0].hit_count == 2);
    return 0;
}
