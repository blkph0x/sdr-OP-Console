#pragma once

#include "sdr/platform/timing/geo_timing_service.hpp"
#include "sdr/platform/timing/smart_scan_scheduler.hpp"

#include <optional>
#include <string>
#include <vector>

namespace sdr::platform::timing {

struct TransmissionWindowRule {
    std::string label {};
    double frequency_hz {0.0};
    int start_minute_utc {0};
    int end_minute_utc {0};
    bool requires_daylight {false};
    bool requires_darkness {false};
    double priority_boost {0.0};
};

class TransmissionWindowDatabase {
public:
    void add_rule(TransmissionWindowRule rule);

    [[nodiscard]] std::vector<ScanWindow> active_windows(int minute_of_day_utc,
                                                         int day_of_year,
                                                         const std::optional<ReceiverLocation>& location = std::nullopt) const;

private:
    std::vector<TransmissionWindowRule> rules_ {};
};

} // namespace sdr::platform::timing
