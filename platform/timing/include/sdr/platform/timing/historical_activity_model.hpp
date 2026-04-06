#pragma once

#include "sdr/platform/timing/smart_scan_scheduler.hpp"

#include <string>
#include <vector>

namespace sdr::platform::timing {

struct ActivityObservation {
    double frequency_hz {0.0};
    int minute_of_day_utc {0};
    double dwell_seconds {0.0};
    double confidence {0.0};
};

class HistoricalActivityModel {
public:
    void add_observation(ActivityObservation observation);

    [[nodiscard]] HistoricalActivityProfile build_profile(double frequency_hz,
                                                          int query_minute_of_day_utc,
                                                          int decay_half_life_minutes = 360) const;

private:
    std::vector<ActivityObservation> observations_ {};
};

} // namespace sdr::platform::timing
