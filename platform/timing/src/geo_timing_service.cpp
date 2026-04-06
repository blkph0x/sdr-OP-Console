#include "sdr/platform/timing/geo_timing_service.hpp"

#include <algorithm>
#include <cmath>

namespace sdr::platform::timing {
namespace {
constexpr double kPi = 3.14159265358979323846;

[[nodiscard]] double deg_to_rad(double degrees) {
    return degrees * kPi / 180.0;
}

[[nodiscard]] int clamp_minute(int minute) {
    return std::clamp(minute, 0, 1439);
}
}

DaylightWindow GeoTimingService::estimate_daylight_window(const ReceiverLocation& location,
                                                          int day_of_year,
                                                          int utc_offset_minutes) const {
    const double latitude_rad = deg_to_rad(std::clamp(location.latitude_deg, -89.0, 89.0));
    const double declination = deg_to_rad(-23.44) * std::cos((2.0 * kPi / 365.0) * (day_of_year + 10.0));
    const double solar_disc = deg_to_rad(-0.833);

    const double numerator = std::sin(solar_disc) - std::sin(latitude_rad) * std::sin(declination);
    const double denominator = std::cos(latitude_rad) * std::cos(declination);
    DaylightWindow window {};

    if (std::fabs(denominator) < 1e-9) {
        window.polar_day = location.latitude_deg > 0 ? (day_of_year >= 80 && day_of_year <= 266) : (day_of_year <= 80 || day_of_year >= 266);
        window.polar_night = !window.polar_day;
        window.sunrise_minute_utc = window.polar_day ? 0 : 720;
        window.sunset_minute_utc = window.polar_day ? 1439 : 720;
        return window;
    }

    const double x = numerator / denominator;
    if (x <= -1.0) {
        window.polar_day = true;
        window.sunrise_minute_utc = 0;
        window.sunset_minute_utc = 1439;
        return window;
    }
    if (x >= 1.0) {
        window.polar_night = true;
        window.sunrise_minute_utc = 720;
        window.sunset_minute_utc = 720;
        return window;
    }

    const double hour_angle = std::acos(x);
    const double daylight_hours = (2.0 * hour_angle * 24.0) / (2.0 * kPi);
    const double solar_noon_utc = 12.0 - (location.longitude_deg / 15.0) - (static_cast<double>(utc_offset_minutes) / 60.0);

    const int sunrise = static_cast<int>(std::round((solar_noon_utc - daylight_hours / 2.0) * 60.0));
    const int sunset = static_cast<int>(std::round((solar_noon_utc + daylight_hours / 2.0) * 60.0));

    window.sunrise_minute_utc = clamp_minute(sunrise);
    window.sunset_minute_utc = clamp_minute(sunset);
    return window;
}

std::vector<GeoScheduledScan> GeoTimingService::apply_location_bias(const ReceiverLocation& location,
                                                                    int minute_of_day_utc,
                                                                    int day_of_year,
                                                                    std::vector<GeoScheduledScan> scans) const {
    const auto daylight = estimate_daylight_window(location, day_of_year);
    const bool is_daylight = daylight.polar_day || (!daylight.polar_night && minute_of_day_utc >= daylight.sunrise_minute_utc && minute_of_day_utc <= daylight.sunset_minute_utc);
    const bool high_latitude = std::fabs(location.latitude_deg) > 55.0;

    for (auto& scan : scans) {
        if (scan.daylight_preferred && is_daylight) {
            scan.score_bias += 1.25;
        }
        if (scan.darkness_preferred && !is_daylight) {
            scan.score_bias += 1.25;
        }
        if (scan.horizon_clearance_required && high_latitude) {
            scan.score_bias += 0.35;
        }
        if (!scan.reason.empty()) {
            scan.reason += "; ";
        }
        scan.reason += is_daylight ? "daylight geometry applied" : "night geometry applied";
    }

    std::sort(scans.begin(), scans.end(), [](const GeoScheduledScan& lhs, const GeoScheduledScan& rhs) {
        if (lhs.score_bias == rhs.score_bias) {
            return lhs.frequency_hz < rhs.frequency_hz;
        }
        return lhs.score_bias > rhs.score_bias;
    });
    return scans;
}

} // namespace sdr::platform::timing
