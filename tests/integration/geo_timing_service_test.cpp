#include "sdr/platform/timing/geo_timing_service.hpp"

#include <cstdlib>
#include <iostream>
#include <vector>

using sdr::platform::timing::GeoScheduledScan;
using sdr::platform::timing::GeoTimingService;
using sdr::platform::timing::ReceiverLocation;

int main() {
    GeoTimingService service;
    ReceiverLocation sydney {-33.8688, 151.2093, 58.0, "gps"};
    const auto daylight = service.estimate_daylight_window(sydney, 100);
    if (daylight.sunrise_minute_utc < 0 || daylight.sunrise_minute_utc > 1439 || daylight.sunset_minute_utc < 0 || daylight.sunset_minute_utc > 1439) {
        std::cerr << "Invalid daylight window\n";
        return EXIT_FAILURE;
    }

    std::vector<GeoScheduledScan> scans {
        {137100000.0, 1.0, true, false, false, "NOAA APT"},
        {7100000.0, 1.0, false, true, false, "HF night utility"},
    };
    const auto ranked = service.apply_location_bias(sydney, daylight.sunrise_minute_utc + 60, 100, scans);
    if (ranked.empty() || ranked.front().frequency_hz != 137100000.0) {
        std::cerr << "Daylight-preferred scan not boosted\n";
        return EXIT_FAILURE;
    }

    std::cout << "geo timing ok\n";
    return EXIT_SUCCESS;
}
