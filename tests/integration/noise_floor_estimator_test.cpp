#include "sdr/dsp/statistics/noise_floor_estimator.hpp"

#include <cassert>
#include <vector>

int main() {
    const std::vector<float> power_db {-102.0f, -100.0f, -101.0f, -99.5f, -20.0f, -18.0f};
    const auto result = sdr::dsp::statistics::NoiseFloorEstimator::estimate(power_db, 0.5);
    assert(result.mean_floor_db < -80.0f);
    assert(result.median_floor_db < -90.0f);
    assert(result.percentile_floor_db < -95.0f);
    return 0;
}
