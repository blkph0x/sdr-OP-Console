#pragma once

#include <string>
#include <vector>

namespace sdr::platform::timing {

struct TimedTarget {
    std::string label {};
    double frequency_hz {0.0};
    double base_priority {1.0};
    bool wait_for_carrier {false};
};

struct ScanWindow {
    std::string label {};
    int start_minute_utc {0};
    int end_minute_utc {0};
    double frequency_hz {0.0};
    double priority_boost {0.0};
};

struct PredictedPassEvent {
    std::string label {};
    int start_minute_utc {0};
    int end_minute_utc {0};
    double peak_elevation_deg {0.0};
    double frequency_hz {0.0};
};

struct HistoricalActivityProfile {
    double frequency_hz {0.0};
    double occupancy_ratio {0.0};
    double hourly_hit_rate {0.0};
    int minutes_since_last_seen {1000000};
};

struct ScheduledTarget {
    std::string label {};
    double frequency_hz {0.0};
    double score {0.0};
    bool wait_for_carrier {false};
    std::vector<std::string> reasons {};
};

class SmartScanScheduler {
public:
    void add_target(TimedTarget target);
    void add_window(ScanWindow window);
    void add_predicted_pass(PredictedPassEvent pass_event);
    void set_historical_activity(HistoricalActivityProfile profile);

    [[nodiscard]] std::vector<ScheduledTarget> build_plan(int minute_of_day_utc) const;

private:
    std::vector<TimedTarget> targets_ {};
    std::vector<ScanWindow> windows_ {};
    std::vector<PredictedPassEvent> predicted_passes_ {};
    std::vector<HistoricalActivityProfile> activity_profiles_ {};
};

} // namespace sdr::platform::timing
