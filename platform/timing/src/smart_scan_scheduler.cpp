#include "sdr/platform/timing/smart_scan_scheduler.hpp"

#include <algorithm>
#include <cmath>

namespace sdr::platform::timing {

namespace {
[[nodiscard]] bool within_window(int minute_of_day_utc, int start_minute_utc, int end_minute_utc) {
    if (start_minute_utc <= end_minute_utc) {
        return minute_of_day_utc >= start_minute_utc && minute_of_day_utc <= end_minute_utc;
    }
    return minute_of_day_utc >= start_minute_utc || minute_of_day_utc <= end_minute_utc;
}
}

void SmartScanScheduler::add_target(TimedTarget target) {
    targets_.push_back(std::move(target));
}

void SmartScanScheduler::add_window(ScanWindow window) {
    windows_.push_back(std::move(window));
}

void SmartScanScheduler::add_predicted_pass(PredictedPassEvent pass_event) {
    predicted_passes_.push_back(std::move(pass_event));
}

void SmartScanScheduler::set_historical_activity(HistoricalActivityProfile profile) {
    for (auto& existing : activity_profiles_) {
        if (std::fabs(existing.frequency_hz - profile.frequency_hz) < 1.0) {
            existing = std::move(profile);
            return;
        }
    }
    activity_profiles_.push_back(std::move(profile));
}

std::vector<ScheduledTarget> SmartScanScheduler::build_plan(int minute_of_day_utc) const {
    std::vector<ScheduledTarget> plan;

    for (const auto& target : targets_) {
        ScheduledTarget scheduled {target.label, target.frequency_hz, target.base_priority, target.wait_for_carrier, {"base priority"}};

        for (const auto& window : windows_) {
            if (std::fabs(window.frequency_hz - target.frequency_hz) < 1.0 &&
                within_window(minute_of_day_utc, window.start_minute_utc, window.end_minute_utc)) {
                scheduled.score += window.priority_boost;
                scheduled.reasons.push_back("active time window");
            }
        }

        for (const auto& pass_event : predicted_passes_) {
            if (std::fabs(pass_event.frequency_hz - target.frequency_hz) < 1.0 &&
                within_window(minute_of_day_utc, pass_event.start_minute_utc, pass_event.end_minute_utc)) {
                scheduled.score += 2.5 + (pass_event.peak_elevation_deg / 20.0);
                scheduled.reasons.push_back("predicted satellite/event pass");
            }
        }

        for (const auto& activity : activity_profiles_) {
            if (std::fabs(activity.frequency_hz - target.frequency_hz) < 1.0) {
                scheduled.score += 0.8 * activity.occupancy_ratio;
                scheduled.score += 0.2 * activity.hourly_hit_rate;
                if (activity.minutes_since_last_seen < 120) {
                    scheduled.score += 0.4;
                    scheduled.reasons.push_back("recent activity revisit boost");
                }
            }
        }

        plan.push_back(std::move(scheduled));
    }

    std::sort(plan.begin(), plan.end(), [](const ScheduledTarget& lhs, const ScheduledTarget& rhs) {
        if (lhs.score == rhs.score) {
            return lhs.frequency_hz < rhs.frequency_hz;
        }
        return lhs.score > rhs.score;
    });

    return plan;
}

} // namespace sdr::platform::timing
