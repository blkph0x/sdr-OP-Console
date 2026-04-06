#pragma once

#include "sdr/detection/core/detector_types.hpp"

#include <string>
#include <vector>

namespace sdr::detection::fixed_threshold {

struct FixedThresholdConfig {
    float threshold_db {-55.0f};
    float min_snr_db {6.0f};
};

class FixedThresholdDetector final : public sdr::detection::core::IDetector {
public:
    explicit FixedThresholdDetector(FixedThresholdConfig config = {}) : config_(config) {}

    [[nodiscard]] std::string_view id() const override { return "fixed-threshold"; }

    [[nodiscard]] sdr::detection::core::DetectionResult process(
        const sdr::dsp::spectrum::SpectrumFrame& frame,
        const sdr::detection::core::DetectorContext&) override {
        sdr::detection::core::DetectionResult result;
        std::vector<float> thresholds(frame.power_db.size(), config_.threshold_db);
        result.traces.push_back({std::string(id()), thresholds});

        for (std::size_t i = 0; i < frame.power_db.size(); ++i) {
            const auto snr_db = frame.power_db[i] - frame.median_noise_floor_db;
            if (frame.power_db[i] < config_.threshold_db || snr_db < config_.min_snr_db) {
                continue;
            }

            result.events.push_back({
                .detector_id = std::string(id()),
                .bin_index = i,
                .absolute_frequency_hz = frame.bin_frequency_hz(i),
                .power_db = frame.power_db[i],
                .threshold_db = config_.threshold_db,
                .snr_db = snr_db,
                .confidence = std::min(1.0f, snr_db / 20.0f),
            });
        }
        return result;
    }

private:
    FixedThresholdConfig config_;
};

} // namespace sdr::detection::fixed_threshold
