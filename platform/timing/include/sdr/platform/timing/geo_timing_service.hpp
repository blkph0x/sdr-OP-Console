#pragma once

#include <string>
#include <vector>

namespace sdr::platform::timing {

struct ReceiverLocation {
    double latitude_deg {0.0};
    double longitude_deg {0.0};
    double altitude_m {0.0};
    std::string source {"manual"};
};

struct GeoScheduledScan {
    double frequency_hz {0.0};
    double score_bias {0.0};
    bool daylight_preferred {false};
    bool darkness_preferred {false};
    bool horizon_clearance_required {false};
    std::string reason {};
};

struct DaylightWindow {
    int sunrise_minute_utc {360};
    int sunset_minute_utc {1080};
    bool polar_day {false};
    bool polar_night {false};
};

class GeoTimingService {
public:
    [[nodiscard]] DaylightWindow estimate_daylight_window(const ReceiverLocation& location,
                                                          int day_of_year,
                                                          int utc_offset_minutes = 0) const;

    [[nodiscard]] std::vector<GeoScheduledScan> apply_location_bias(
        const ReceiverLocation& location,
        int minute_of_day_utc,
        int day_of_year,
        std::vector<GeoScheduledScan> scans) const;
};

} // namespace sdr::platform::timing
