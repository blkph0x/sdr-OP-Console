#include "sdr/platform/timing/satellite_pass_service.hpp"

#include <algorithm>
#include <cmath>

namespace sdr::platform::timing {
std::vector<PredictedPassEvent> SatellitePassService::predict_passes(const PassPredictionRequest& request) const {
    std::vector<PredictedPassEvent> passes;
    const double latitude_factor = std::clamp(std::fabs(request.location.latitude_deg) / 75.0, 0.15, 1.0);
    const double period = std::max(70.0, request.profile.nominal_period_minutes);
    const int estimated_passes = std::max(1, static_cast<int>(std::ceil(request.duration_minutes / period)));
    const int start_bias = static_cast<int>(std::fabs(request.location.longitude_deg)) % 23;

    for (int index = 0; index < estimated_passes; ++index) {
        const int pass_start = request.start_minute_utc + start_bias + static_cast<int>(std::round(index * period));
        if (pass_start >= request.start_minute_utc + request.duration_minutes) {
            break;
        }

        const double phase = static_cast<double>((request.day_of_year + index * 7) % 360);
        const double geometry = 0.5 + 0.5 * std::sin(phase * 3.14159265358979323846 / 180.0);
        const double peak_elevation = std::clamp(12.0 + 68.0 * latitude_factor * geometry, 5.0, 89.0);
        const int duration = std::clamp(static_cast<int>(std::round(7.0 + peak_elevation / 8.0)), 6, 18);

        passes.push_back(PredictedPassEvent {
            request.profile.satellite_id + " " + request.profile.downlink_label,
            std::max(0, pass_start),
            std::min(1439, pass_start + duration),
            peak_elevation,
            request.profile.downlink_frequency_hz,
        });
    }

    return passes;
}

} // namespace sdr::platform::timing
