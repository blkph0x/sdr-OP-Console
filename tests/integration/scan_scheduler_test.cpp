#include "sdr/scanning/core/scan_scheduler.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    sdr::scanning::core::ScanScheduler scheduler;
    scheduler.add_range({100e6, 100.2e6, 100e3, 2});
    const auto plan = scheduler.plan();
    if (plan.size() != 3U) {
        std::cerr << "unexpected scan plan size\n";
        return 1;
    }

    const auto first = scheduler.next();
    std::vector<sdr::detection::core::DetectionEvent> events {{"fixed_threshold", 0, 100.2e6, -10.0f, -20.0f, 10.0f, 1.0f}};
    scheduler.note_activity(events);
    const auto prioritized = scheduler.next();
    if (std::fabs(prioritized.center_frequency_hz - 100.2e6) > 1.0) {
        std::cerr << "activity prioritization failed\n";
        return 1;
    }
    (void) first;
    return 0;
}
