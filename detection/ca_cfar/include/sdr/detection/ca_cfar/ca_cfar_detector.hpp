#pragma once

#include "sdr/detection/core/detector_types.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace sdr::detection::ca_cfar {

struct CaCfarConfig {
    std::size_t training_cells {12};
    std::size_t guard_cells {2};
    float threshold_offset_db {8.0f};
    float min_snr_db {6.0f};
};

class CaCfarDetector final : public sdr::detection::core::IDetector {
public:
    explicit CaCfarDetector(CaCfarConfig config = {}) : config_(config) {
        if (config_.training_cells == 0U) {
            throw std::invalid_argument("CA-CFAR requires at least one training cell");
        }
    }

    [[nodiscard]] std::string_view id() const override { return "ca-cfar"; }

    [[nodiscard]] sdr::detection::core::DetectionResult process(
        const sdr::dsp::spectrum::SpectrumFrame& frame,
        const sdr::detection::core::DetectorContext&) override {
        sdr::detection::core::DetectionResult result;
        result.traces.push_back({std::string(id()), std::vector<float>(frame.power_db.size(), frame.median_noise_floor_db)});
        auto& thresholds = result.traces.back().threshold_db;

        const auto window = config_.training_cells + config_.guard_cells;
        if (frame.power_db.size() <= window * 2U) {
            return result;
        }

        for (std::size_t cut = window; cut + window < frame.power_db.size(); ++cut) {
            double noise_sum = 0.0;
            std::size_t noise_count = 0;

            for (std::size_t i = cut - window; i < cut - config_.guard_cells; ++i) {
                noise_sum += frame.power_db[i];
                ++noise_count;
            }
            for (std::size_t i = cut + config_.guard_cells + 1U; i <= cut + window; ++i) {
                noise_sum += frame.power_db[i];
                ++noise_count;
            }

            const auto local_noise_db = static_cast<float>(noise_sum / static_cast<double>(std::max<std::size_t>(1U, noise_count)));
            const auto threshold_db = local_noise_db + config_.threshold_offset_db;
            thresholds[cut] = threshold_db;
            const auto snr_db = frame.power_db[cut] - local_noise_db;

            if (frame.power_db[cut] >= threshold_db && snr_db >= config_.min_snr_db) {
                result.events.push_back({
                    .detector_id = std::string(id()),
                    .bin_index = cut,
                    .absolute_frequency_hz = frame.bin_frequency_hz(cut),
                    .power_db = frame.power_db[cut],
                    .threshold_db = threshold_db,
                    .snr_db = snr_db,
                    .confidence = std::min(1.0f, snr_db / 18.0f),
                });
            }
        }

        return result;
    }

private:
    CaCfarConfig config_;
};

} // namespace sdr::detection::ca_cfar
