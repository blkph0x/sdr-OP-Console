#pragma once

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace sdr::dsp::statistics {

class NoiseFloorEstimator {
public:
    struct Result {
        float mean_floor_db {-120.0f};
        float median_floor_db {-120.0f};
        float percentile_floor_db {-120.0f};
    };

    [[nodiscard]] static Result estimate(const std::vector<float>& power_db, double percentile = 0.2) {
        if (power_db.empty()) {
            throw std::invalid_argument("noise floor estimator requires non-empty power vector");
        }
        if (percentile <= 0.0 || percentile > 1.0) {
            throw std::invalid_argument("noise floor percentile must be within (0,1]");
        }

        std::vector<float> sorted(power_db.begin(), power_db.end());
        std::sort(sorted.begin(), sorted.end());

        const auto percentile_index = static_cast<std::size_t>(
            std::clamp<std::size_t>(static_cast<std::size_t>(sorted.size() * percentile), 0U, sorted.size() - 1U));
        const auto median_index = sorted.size() / 2U;

        double sum = 0.0;
        const auto sample_count = std::max<std::size_t>(1U, percentile_index + 1U);
        for (std::size_t i = 0; i < sample_count; ++i) {
            sum += sorted[i];
        }

        return Result {
            .mean_floor_db = static_cast<float>(sum / static_cast<double>(sample_count)),
            .median_floor_db = sorted[median_index],
            .percentile_floor_db = sorted[percentile_index],
        };
    }
};

} // namespace sdr::dsp::statistics
