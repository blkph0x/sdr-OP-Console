#include "sdr/platform/timing/historical_activity_model.hpp"

#include <algorithm>
#include <cmath>

namespace sdr::platform::timing {

namespace {
[[nodiscard]] int circular_minute_distance(int lhs, int rhs) {
    const int diff = std::abs(lhs - rhs);
    return std::min(diff, 1440 - diff);
}
}

void HistoricalActivityModel::add_observation(ActivityObservation observation) {
    observations_.push_back(std::move(observation));
}

HistoricalActivityProfile HistoricalActivityModel::build_profile(double frequency_hz,
                                                                 int query_minute_of_day_utc,
                                                                 int decay_half_life_minutes) const {
    HistoricalActivityProfile profile {};
    profile.frequency_hz = frequency_hz;

    double weighted_hits = 0.0;
    double weighted_dwell = 0.0;
    double total_weight = 0.0;
    int nearest_minutes = 1000000;

    for (const auto& observation : observations_) {
        if (std::fabs(observation.frequency_hz - frequency_hz) > 1.0) {
            continue;
        }

        const int distance_minutes = circular_minute_distance(observation.minute_of_day_utc, query_minute_of_day_utc);
        nearest_minutes = std::min(nearest_minutes, distance_minutes);
        const double weight = std::exp(-std::log(2.0) * static_cast<double>(distance_minutes) /
                                       std::max(1, decay_half_life_minutes));
        total_weight += weight;
        weighted_hits += weight * observation.confidence;
        weighted_dwell += weight * std::min(1.0, observation.dwell_seconds / 60.0);
    }

    if (total_weight > 0.0) {
        profile.occupancy_ratio = std::clamp(weighted_dwell / total_weight, 0.0, 1.0);
        profile.hourly_hit_rate = std::clamp((weighted_hits / total_weight) * 6.0, 0.0, 20.0);
        profile.minutes_since_last_seen = nearest_minutes;
    }

    return profile;
}

} // namespace sdr::platform::timing
