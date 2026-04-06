#include "sdr/platform/timing/smart_scan_scheduler.hpp"

#include <iostream>

int main() {
    sdr::platform::timing::SmartScanScheduler scheduler;
    scheduler.add_target({"NOAA APT", 137.1e6, 1.0, true});
    scheduler.add_target({"Control Channel", 853.9875e6, 1.2, false});

    scheduler.add_window({"Morning utility window", 350, 430, 853.9875e6, 1.5});
    scheduler.add_predicted_pass({"NOAA-19", 360, 390, 62.0, 137.1e6});
    scheduler.set_historical_activity({853.9875e6, 0.8, 1.6, 20});

    const auto plan = scheduler.build_plan(370);
    if (plan.size() != 2U) {
        std::cerr << "unexpected plan size\n";
        return 1;
    }
    if (plan.front().label != "NOAA APT") {
        std::cerr << "expected pass-priority target first, got " << plan.front().label << '\n';
        return 1;
    }
    if (!plan.front().wait_for_carrier) {
        std::cerr << "expected wait-for-carrier target\n";
        return 1;
    }

    return 0;
}
