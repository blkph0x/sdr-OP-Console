#pragma once

#include "sdr/platform/timing/geo_timing_service.hpp"
#include "sdr/platform/timing/smart_scan_scheduler.hpp"

#include <string>
#include <vector>

namespace sdr::platform::timing {

struct WeatherSatProfile {
    std::string satellite_id {};
    std::string downlink_label {};
    double downlink_frequency_hz {0.0};
    double nominal_period_minutes {101.0};
    double inclination_deg {98.0};
    bool daylight_preferred {false};
};

struct PassPredictionRequest {
    ReceiverLocation location {};
    WeatherSatProfile profile {};
    int start_minute_utc {0};
    int duration_minutes {24 * 60};
    int day_of_year {1};
};

class SatellitePassService {
public:
    [[nodiscard]] std::vector<PredictedPassEvent> predict_passes(const PassPredictionRequest& request) const;
};

} // namespace sdr::platform::timing
