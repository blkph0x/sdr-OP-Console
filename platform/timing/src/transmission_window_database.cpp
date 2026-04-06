#include "sdr/platform/timing/transmission_window_database.hpp"

#include "sdr/platform/timing/geo_timing_service.hpp"

namespace sdr::platform::timing {
void TransmissionWindowDatabase::add_rule(TransmissionWindowRule rule) {
    rules_.push_back(std::move(rule));
}

std::vector<ScanWindow> TransmissionWindowDatabase::active_windows(int minute_of_day_utc,
                                                                   int day_of_year,
                                                                   const std::optional<ReceiverLocation>& location) const {
    std::vector<ScanWindow> active;
    GeoTimingService geo_timing;
    DaylightWindow daylight {};
    if (location.has_value()) {
        daylight = geo_timing.estimate_daylight_window(*location, day_of_year);
    }
    const bool is_daylight = !location.has_value() ? true :
        (daylight.polar_day || (!daylight.polar_night && minute_of_day_utc >= daylight.sunrise_minute_utc && minute_of_day_utc <= daylight.sunset_minute_utc));

    for (const auto& rule : rules_) {
        const bool in_window = rule.start_minute_utc <= rule.end_minute_utc
            ? (minute_of_day_utc >= rule.start_minute_utc && minute_of_day_utc <= rule.end_minute_utc)
            : (minute_of_day_utc >= rule.start_minute_utc || minute_of_day_utc <= rule.end_minute_utc);
        if (!in_window) {
            continue;
        }
        if (rule.requires_daylight && !is_daylight) {
            continue;
        }
        if (rule.requires_darkness && is_daylight) {
            continue;
        }
        active.push_back(ScanWindow {rule.label, rule.start_minute_utc, rule.end_minute_utc, rule.frequency_hz, rule.priority_boost});
    }

    return active;
}

} // namespace sdr::platform::timing
