#include "sdr/platform/timing/historical_activity_model.hpp"

#include <cassert>

int main() {
    using namespace sdr::platform::timing;

    HistoricalActivityModel model;
    model.add_observation({137100000.0, 360, 45.0, 0.9});
    model.add_observation({137100000.0, 372, 50.0, 0.8});
    model.add_observation({137100000.0, 900, 15.0, 0.3});

    const auto morning = model.build_profile(137100000.0, 365);
    const auto evening = model.build_profile(137100000.0, 905);

    assert(morning.occupancy_ratio > evening.occupancy_ratio);
    assert(morning.hourly_hit_rate > evening.hourly_hit_rate);
    assert(morning.minutes_since_last_seen < 10);
    return 0;
}
