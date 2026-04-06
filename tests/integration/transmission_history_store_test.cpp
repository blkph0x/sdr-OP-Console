#include "sdr/platform/timing/transmission_history_store.hpp"

#include <cassert>
#include <cstdio>
#include <string>

int main() {
    using namespace sdr::platform::timing;

    const std::string path = "transmission_history_store_test.db";
    std::remove(path.c_str());

    {
        TransmissionHistoryStore store(path);
        assert(store.is_open());
        assert(store.record_observation({162550000.0, 120, 35.0, 0.8}));
        assert(store.record_observation({162550000.0, 126, 40.0, 0.85}));
        assert(store.record_observation({162550000.0, 800, 10.0, 0.2}));

        const auto profile = store.build_profile(162550000.0, 123);
        assert(profile.occupancy_ratio > 0.4);
        assert(profile.hourly_hit_rate > 1.0);
        assert(profile.minutes_since_last_seen < 5);
    }

    std::remove(path.c_str());
    return 0;
}
