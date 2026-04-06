#pragma once

#include "sdr/detection/core/detector_types.hpp"

#include <algorithm>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace sdr::analytics::core {

struct OccupancyBinSummary {
    double bin_frequency_hz {0.0};
    std::size_t hit_count {0};
    float mean_power_db {0.0f};
};

class EventAnalytics {
public:
    static std::vector<OccupancyBinSummary> build_occupancy(
        const std::vector<sdr::detection::core::DetectionEvent>& events,
        double bin_size_hz) {
        std::map<long long, std::pair<std::size_t, double>> buckets;
        for (const auto& event : events) {
            const auto bucket_key = static_cast<long long>(event.absolute_frequency_hz / bin_size_hz);
            auto& bucket = buckets[bucket_key];
            bucket.first += 1U;
            bucket.second += event.power_db;
        }

        std::vector<OccupancyBinSummary> output;
        output.reserve(buckets.size());
        for (const auto& [key, value] : buckets) {
            output.push_back({
                .bin_frequency_hz = static_cast<double>(key) * bin_size_hz,
                .hit_count = value.first,
                .mean_power_db = static_cast<float>(value.second / static_cast<double>(std::max<std::size_t>(1U, value.first))),
            });
        }
        return output;
    }
};

} // namespace sdr::analytics::core
