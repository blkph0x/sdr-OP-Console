#include "sdr/platform/timing/satellite_pass_service.hpp"

#include <cstdlib>
#include <iostream>

using namespace sdr::platform::timing;

int main() {
    SatellitePassService service;
    PassPredictionRequest request {};
    request.location = ReceiverLocation {47.6062, -122.3321, 20.0, "manual"};
    request.profile = WeatherSatProfile {"NOAA-19", "APT", 137100000.0, 102.0, 98.7, true};
    request.start_minute_utc = 0;
    request.duration_minutes = 12 * 60;
    request.day_of_year = 120;

    const auto passes = service.predict_passes(request);
    if (passes.empty()) {
        std::cerr << "Expected at least one pass\n";
        return EXIT_FAILURE;
    }
    if (passes.front().frequency_hz != request.profile.downlink_frequency_hz) {
        std::cerr << "Unexpected frequency\n";
        return EXIT_FAILURE;
    }
    if (passes.front().peak_elevation_deg <= 0.0) {
        std::cerr << "Expected positive elevation\n";
        return EXIT_FAILURE;
    }

    std::cout << "satellite pass ok\n";
    return EXIT_SUCCESS;
}
